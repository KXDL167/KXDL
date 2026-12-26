#include "mainwindow.h"

#include <QApplication>
#include <QCoreApplication>

int main(int argc, char *argv[])
{
  QApplication app(argc, argv);
  QCoreApplication::setOrganizationName(QStringLiteral("Read It"));
  QCoreApplication::setApplicationName(QStringLiteral("Read It Desktop"));

  MainWindow window;
  window.show();
  return app.exec();
}
