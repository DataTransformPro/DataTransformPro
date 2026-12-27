#include "Theme.h"

#include <QFile>
#include <QRegularExpression>
#include <algorithm>
#include <fstream>
#include <iomanip>
#include <nlohmann/json.hpp>
#include <spdlog/sinks/basic_file_sink.h>

#include "io/Directory.h"

namespace dtp {

constexpr std::string_view THEME_ID = "id";
constexpr std::string_view THEME_NAME = "name";
constexpr std::string_view THEME_STYLE_SHEET = "stylesheet";
constexpr std::string_view THEME_CHART_PEN = "chartPen";
constexpr std::string_view THEME_COLORS = "colors";
constexpr std::string_view THEME_BACKGROUND = "background";

static auto logger = spdlog::basic_logger_mt("Theme", LOG_FILE());

const std::string& Theme::name() const {
    return _name;
}

void Theme::setId(const Id& id) {
    _id = id;
}

void Theme::setStyleSheet(const std::string& stylesheet) {
    _stylesheet = stylesheet;
}

const std::string& Theme::stylesheet() const {
    return _stylesheet;
}

const Id& Theme::id() const {
    return _id;
}

void Theme::setName(const std::string& name) {
    _name = name;
}

// loads the theme from a json file; returns false (leaving this theme unchanged) if the file is
// missing or invalid
bool Theme::load(const std::filesystem::path& path) {
    try {
        if (!std::filesystem::exists(path)) {
            logger->warn("Theme file [{}] not found - using existing theme", path.string());
            return false;
        }

        std::ifstream in(path);
        const nlohmann::json themeJson = nlohmann::json::parse(in);

        // read everything into locals first so a bad/missing key leaves this theme untouched
        Id id = themeJson.at(THEME_ID).get<std::string>();
        std::string name = themeJson.at(THEME_NAME).get<std::string>();
        std::string stylesheet = themeJson.at(THEME_STYLE_SHEET).get<std::string>();
        const QColor chartPen(QString::fromStdString(themeJson.at(THEME_CHART_PEN).get<std::string>()));

        std::unordered_map<std::string, QColor> colors;
        const auto colorsIt = themeJson.find(THEME_COLORS);
        if (colorsIt != themeJson.end() && colorsIt->is_object()) {
            for (const auto& [key, value] : colorsIt->items()) {
                colors[key] = QColor(QString::fromStdString(value.get<std::string>()));
            }
        }

        _id = std::move(id);
        _name = std::move(name);
        _stylesheet = std::move(stylesheet);
        _chartPen = chartPen;
        _colors = std::move(colors);

        // optional - theme files written before it existed fall back to the stylesheet
        const auto backgroundIt = themeJson.find(THEME_BACKGROUND);
        if (backgroundIt != themeJson.end() && backgroundIt->is_string()) {
            _background = QColor(QString::fromStdString(backgroundIt->get<std::string>()));
        } else if (!loadBackgroundFromStyleSheet()) {
            _background = QColor();
            logger->warn("Theme [{}] has no background colour - column colours will not be contrast adjusted", _name);
        }
        return true;
    } catch (const std::exception& err) {
        logger->error("Theme file [{}] load failed: {}", path.string(), err.what());
    }
    return false;
}

bool Theme::isValid() const {
    return _id != NO_ID;
}

void Theme::save(const std::filesystem::path& path) const {
    try {
        std::filesystem::create_directories(path.parent_path());

        nlohmann::ordered_json themeJson;
        themeJson[THEME_ID] = _id;
        themeJson[THEME_NAME] = _name;
        themeJson[THEME_STYLE_SHEET] = _stylesheet;
        themeJson[THEME_CHART_PEN] = _chartPen.name().toStdString();

        nlohmann::ordered_json colorsObj;
        for (const auto& [key, color] : _colors) {
            colorsObj[key] = color.name().toStdString();
        }
        themeJson[THEME_COLORS] = colorsObj;
        if (_background.isValid()) themeJson[THEME_BACKGROUND] = _background.name().toStdString();

        std::ofstream out(path.string());
        if (!out.is_open()) {
            logger->error("Theme file [{}] save failed: could not open file for writing", path.string());
            return;
        }
        out << std::setw(4) << themeJson;
        out.close();
        if (out.fail()) logger->error("Theme file [{}] save failed: write error", path.string());
    } catch (const std::exception& err) {
        logger->error("Theme file [{}] save failed: {}", path.string(), err.what());
    }
}

QColor Theme::color(const std::string& name) const {
    const auto it = _colors.find(name);
    return it != _colors.end() ? it->second : QColor();
}

// colour stored under name (tag or id), or defaultColor (e.g. '#636363') if the theme has none
QColor Theme::color(const std::string& name, const std::string& defaultColor) const {
    const auto it = _colors.find(name);
    return it != _colors.end() ? it->second : QColor::fromString(defaultColor);
}

const QColor& Theme::chartPen() const {
    return _chartPen;
}

void Theme::setColor(const std::string& name, const QColor& color) {
    _colors[name] = color;
}

void Theme::setChartPen(const QColor& color) {
    _chartPen = color;
}

void Theme::setBackground(const QColor& color) {
    _background = color;
}

const QColor& Theme::background() const {
    return _background;
}

bool Theme::loadBackgroundFromStyleSheet() {
    QFile file(QString::fromStdString(_stylesheet));  // a ":/" resource path or a file path
    if (!file.open(QFile::ReadOnly | QFile::Text)) {
        logger->debug("Theme [{}] stylesheet [{}] not readable for background colour", _name, _stylesheet);
        return false;
    }
    const QColor color = tableBackground(QString::fromUtf8(file.readAll()));
    if (!color.isValid()) return false;
    _background = color;
    return true;
}

QColor tableBackground(const QString& styleSheet) {
    static const QRegularExpression comment(R"(/\*.*?\*/)", QRegularExpression::DotMatchesEverythingOption);
    static const QRegularExpression rule(R"(([^{}]+)\{([^{}]*)\})");
    static const QRegularExpression background(R"((?:^|[;\s])background(?:-color)?\s*:\s*([^;]+))");
    static const QRegularExpression rgb(R"(^rgb\(\s*(\d+)\s*,\s*(\d+)\s*,\s*(\d+)\s*\)$)");

    QString text = styleSheet;
    text.remove(comment);

    QColor result;
    auto rules = rule.globalMatch(text);
    while (rules.hasNext()) {
        const QRegularExpressionMatch match = rules.next();
        const QStringList selectors = match.captured(1).split(',');
        const bool isTable = std::ranges::any_of(selectors, [](const QString& s) { return s.trimmed() == "QTableView"; });
        if (!isTable) continue;

        // a later declaration in the same rule overrides an earlier one
        auto declarations = background.globalMatch(match.captured(2));
        while (declarations.hasNext()) {
            const QString value = declarations.next().captured(1).trimmed();
            const QRegularExpressionMatch rgbMatch = rgb.match(value);
            const QColor color = rgbMatch.hasMatch() ? QColor(rgbMatch.captured(1).toInt(), rgbMatch.captured(2).toInt(), rgbMatch.captured(3).toInt())
                                                     : QColor::fromString(value);
            if (color.isValid()) result = color;  // later rules override earlier ones, as in CSS
        }
    }
    return result;
}

}  // namespace dtp
