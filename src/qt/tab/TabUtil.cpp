#include "TabUtil.h"

namespace dtp {

DataFrameTab* findTabByName(const QTabWidget* tab, const std::string& name) {
    if (!tab)
        return nullptr;
    for (int i = 0; i < tab->count(); i++) {
        DataFrameTab* df = dynamic_cast<DataFrameTab*>(tab->widget(i));
        if (df && df->name() == name) {
            return df;
        }
    }
    return nullptr;
}

void selectTabByName(QTabWidget* tab, const std::string& name) {
    if (!tab)
        return;
    for (int i = 0; i < tab->count(); i++) {
        const DataFrameTab* df = dynamic_cast<DataFrameTab*>(tab->widget(i));
        if (df) {
            if (df->name() == name) {
                tab->setCurrentIndex(i);
                break;
            }
        }
    }
}
}  // namespace dtp
