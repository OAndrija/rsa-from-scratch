#ifndef VAJA1_MAINWINDOW_H
#define VAJA1_MAINWINDOW_H

#include <QMainWindow>
#include <functional>

#include "core/LCG.h"

class QLineEdit;
class QPlainTextEdit;

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);

private:
    QWidget* createLcgTab();
    QWidget* createPrimeTab();
    QWidget* createRsaTab();
    QWidget* createFileTab();
    QWidget* createBenchmarkTab();

    void log(const QString& text);
    bool readNumber(QLineEdit* edit, const QString& name, unsigned long long max, unsigned long long& out);
    void runInBackground(QWidget* toDisable, std::function<QString()> job);

    LCG lcg;
    QPlainTextEdit* logView = nullptr;
};

#endif //VAJA1_MAINWINDOW_H