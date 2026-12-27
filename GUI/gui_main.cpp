#include "BLL/route_manager.h"
#include "gui_utils.h"
#include "main_window.h"

#include <QApplication>
#include <QMessageBox>

#include <exception>

int main(int argc, char* argv[]) {
    QApplication application(argc, argv);
    try {
        MapDataAccess dataAccess;
        RouteManager routeManager(dataAccess);
        if (!routeManager.isReady()) {
            QMessageBox::critical(nullptr, "Loi du lieu ban do",
                                  gui::qString(routeManager.getLoadError()));
            return 1;
        }
        if (routeManager.getMapView().intersectionCount == 0) {
            QMessageBox::critical(nullptr, "Loi du lieu ban do",
                                  "Ban do khong co giao lo nao.");
            return 1;
        }
        gui::MainWindow window(routeManager);
        window.show();
        return application.exec();
    } catch (const std::exception& error) {
        QMessageBox::critical(nullptr, "Loi chuong trinh", QString::fromUtf8(error.what()));
    } catch (...) {
        QMessageBox::critical(nullptr, "Loi chuong trinh", "Loi khong xac dinh.");
    }
    return 1;
}
