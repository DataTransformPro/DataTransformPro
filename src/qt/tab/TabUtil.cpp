#include "TabUtil.h"

namespace dtp {

DataFrameTab* findTabByName(const QTabWidget* tab, const std::string& name) {
    for (int i = 0; i < tab->count(); i++) {
        DataFrameTab* df = dynamic_cast<DataFrameTab*>(tab->widget(i));
        if (df != nullptr && df->name() == name) {
            return df;
        }
    }
    return nullptr;
}

}  // namespace dtp
