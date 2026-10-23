#ifndef DTP_THEME_H
#define DTP_THEME_H

#include "core/Id.h"

#include <QColor>
#include <QString>
#include <filesystem>
#include <memory>
#include <string>
#include <unordered_map>

namespace dtp {

class Theme {
    Id _id = NO_ID;
    std::string _name;
    std::string _stylesheet;
    std::unordered_map<std::string, QColor> _colors;
    QColor _chartPen;
    QColor _background;  // table background - column colours are adjusted for contrast against it

   public:
    Theme() = default;
    ~Theme() = default;

    const std::string& name() const;

    void setId(const Id& id);

    void setStyleSheet(const std::string& stylesheet);

    bool isValid() const;

    bool load(const std::filesystem::path& path);

    void save(const std::filesystem::path& path) const;

    const Id& id() const;

    void setName(const std::string& name);

    void setChartPen(const QColor& color);

    void setColor(const std::string& name, const QColor& color);

    QColor color(const std::string& name) const;

    QColor color(const std::string& name, const std::string& defaultColor) const;

    const std::string& stylesheet() const;

    const QColor& chartPen() const;

    void setBackground(const QColor& color);

    // invalid if unknown (not in the theme json and not found in the stylesheet)
    const QColor& background() const;

    // sets background from the QTableView rule in the stylesheet file; false (background unchanged) if
    // the file can't be read or has no plain-colour QTableView background
    bool loadBackgroundFromStyleSheet();

    Theme(const Theme&) = delete;

    Theme(Theme&&) = delete;

    Theme& operator=(const Theme&) = delete;

    Theme& operator=(Theme&&) = delete;
};

using ThemePtr = std::shared_ptr<Theme>;

// background colour (background-color or background) of the last QTableView rule in qss text;
// invalid if there is none or it isn't a plain colour (e.g. a gradient)
QColor tableBackground(const QString& styleSheet);

}  // namespace dtp

#endif
