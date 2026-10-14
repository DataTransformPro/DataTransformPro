#include "Theme.h"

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

}  // namespace dtp
