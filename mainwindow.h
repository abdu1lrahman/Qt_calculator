#pragma once

#include <QMainWindow>
#include <QKeyEvent>
#include <QString>

QT_BEGIN_NAMESPACE
namespace Ui
{
    class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private:
    Ui::MainWindow *ui;
    bool justEvaluated = false;

    void setupConnections();
    void appendToken(const QString &token, bool isOperator = false);
    void clearDisplay();
    void deleteLast();
    void evaluateExpression();
};
