#include "../full/helper/TabHelper.h"

std::string selectedTabText(const QTabWidget* tab) {
    int currentIndex = tab->currentIndex();
    QString selectedTabText = tab->tabText(currentIndex);
    return selectedTabText.toStdString();
}