#include "mainwindow.h"
#include "ui_mainwindow.h"

#include <QPushButton>
#include <cmath>
#include <stdexcept>
#include <utility>
#include <vector>

namespace {

const double kPi = 3.14159265358979323846;
const double kE  = 2.71828182845904523536;
const QChar kPiChar(0x03C0);   // π
const QChar kSqrtChar(0x221A); // √

class ExpressionParser {
public:
    explicit ExpressionParser(const QString &expr) : s(expr) {}

    double parse() {
        double value = parseExpression();
        skipSpaces();
        if (pos < s.size()) {
            throw std::runtime_error("Unexpected character");
        }
        return value;
    }

private:
    QString s;
    qsizetype pos = 0;

    void skipSpaces() {
        while (pos < s.size() && s[pos].isSpace()) {
            ++pos;
        }
    }

    QChar peek() {
        skipSpaces();
        return pos < s.size() ? s[pos] : QChar();
    }

    bool match(QChar c) {
        if (peek() == c) {
            ++pos;
            return true;
        }
        return false;
    }

    bool matchWord(const QString &word) {
        skipSpaces();
        if (s.mid(pos, word.size()) == word) {
            qsizetype end = pos + word.size();
            if (end == s.size() || !s[end].isLetter()) {
                pos = end;
                return true;
            }
        }
        return false;
    }

    // Addition and subtraction
    double parseExpression() {
        double left = parseTerm();
        while (true) {
            if (match('+')) {
                left += parseTerm();
            } else if (match('-')) {
                left -= parseTerm();
            } else {
                break;
            }
        }
        return left;
    }

    // Multiplication, division, and implicit multiplication (e.g., 2π, 3(4+5))
    double parseTerm() {
        double left = parseUnary();
        while (true) {
            if (match('*')) {
                left *= parseUnary();
            } else if (match('/')) {
                double right = parseUnary();
                if (right == 0.0) {
                    throw std::runtime_error("Division by zero");
                }
                left /= right;
            } else {
                QChar next = peek();
                if (next == '(' || next == kPiChar || next == kSqrtChar || next.isLetter()) {
                    left *= parseUnary();
                } else {
                    break;
                }
            }
        }
        return left;
    }

    // Unary + and -
    double parseUnary() {
        if (match('+')) return parseUnary();
        if (match('-')) return -parseUnary();
        return parsePower();
    }

    // Right-associative exponentiation (supports 2^3^2 and 2^-3)
    double parsePower() {
        double base = parsePostfix();
        if (match('^')) {
            double exponent = parseUnary();
            return std::pow(base, exponent);
        }
        return base;
    }

    // Postfix factorial (x!)
    double parsePostfix() {
        double val = parsePrimary();
        while (match('!')) {
            if (val < 0.0 || std::floor(val) != val || val > 170.0) {
                throw std::runtime_error("Invalid factorial");
            }
            double fact = 1.0;
            for (int i = 2; i <= static_cast<int>(val); ++i) {
                fact *= i;
            }
            val = fact;
        }
        return val;
    }

    // Parentheses, constants, scientific functions, and numbers
    double parsePrimary() {
        if (match('(')) {
            double val = parseExpression();
            if (!match(')')) {
                throw std::runtime_error("Missing ')'");
            }
            return val;
        }

        if (match(kPiChar)) return kPi;
        if (matchWord("e")) return kE;

        if (match(kSqrtChar)) {
            double arg = parseFunctionArg();
            if (arg < 0.0) throw std::runtime_error("Invalid sqrt");
            return std::sqrt(arg);
        }
        if (matchWord("sin")) return std::sin(parseFunctionArg());
        if (matchWord("cos")) return std::cos(parseFunctionArg());
        if (matchWord("tan")) return std::tan(parseFunctionArg());
        if (matchWord("log")) {
            double arg = parseFunctionArg();
            if (arg <= 0.0) throw std::runtime_error("Invalid log");
            return std::log10(arg);
        }
        if (matchWord("ln")) {
            double arg = parseFunctionArg();
            if (arg <= 0.0) throw std::runtime_error("Invalid ln");
            return std::log(arg);
        }

        return parseNumber();
    }

    double parseFunctionArg() {
        if (match('(')) {
            double val = parseExpression();
            if (!match(')')) {
                throw std::runtime_error("Missing ')'");
            }
            return val;
        }
        return parseUnary();
    }

    double parseNumber() {
        skipSpaces();
        qsizetype start = pos;
        bool hasDigit = false;
        bool hasDot = false;

        while (pos < s.size()) {
            if (s[pos].isDigit()) {
                hasDigit = true;
                ++pos;
            } else if (s[pos] == '.' && !hasDot) {
                hasDot = true;
                ++pos;
            } else {
                break;
            }
        }

        if (!hasDigit) {
            throw std::runtime_error("Expected number");
        }

        // Parse scientific notation (e.g., 1.5e-05) without breaking 2e
        if (pos < s.size() && (s[pos] == 'e' || s[pos] == 'E')) {
            qsizetype expPos = pos + 1;
            if (expPos < s.size() && (s[expPos] == '+' || s[expPos] == '-')) {
                ++expPos;
            }
            if (expPos < s.size() && s[expPos].isDigit()) {
                pos = expPos;
                while (pos < s.size() && s[pos].isDigit()) {
                    ++pos;
                }
            }
        }

        bool ok = false;
        double val = s.mid(start, pos - start).toDouble(&ok);
        if (!ok) {
            throw std::runtime_error("Invalid number");
        }
        return val;
    }
};

} // namespace

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent), ui(new Ui::MainWindow) {
    ui->setupUi(this);
    setupConnections();
}

MainWindow::~MainWindow() {
    delete ui;
}

void MainWindow::setupConnections() {
    // Values, digits, parentheses, constants, and functions
    const std::vector<std::pair<QPushButton *, QString>> valueButtons = {
        // Basic tab
        {ui->btnBasic0, "0"}, {ui->btnBasic1, "1"}, {ui->btnBasic2, "2"},
        {ui->btnBasic3, "3"}, {ui->btnBasic4, "4"}, {ui->btnBasic5, "5"},
        {ui->btnBasic6, "6"}, {ui->btnBasic7, "7"}, {ui->btnBasic8, "8"},
        {ui->btnBasic9, "9"}, {ui->btnBasicDot, "."},
        {ui->btnBasicLeftBracet, "("},  // matches .ui spelling
        {ui->btnBasicRightBracit, ")"}, // matches .ui spelling

        // Scientific tab
        {ui->btnSci0, "0"}, {ui->btnSci1, "1"}, {ui->btnSci2, "2"},
        {ui->btnSci3, "3"}, {ui->btnSci4, "4"}, {ui->btnSci5, "5"},
        {ui->btnSci6, "6"}, {ui->btnSci7, "7"}, {ui->btnSci8, "8"},
        {ui->btnSci9, "9"}, {ui->btnSciDot, "."},
        {ui->btnSciLeftBracit, "("},
        {ui->btnSciRightBracit, ")"},
        {ui->btnSciSin, "sin("},
        {ui->btnSciCos, "cos("},
        {ui->btnSciTan, "tan("},
        {ui->btnSciLog, "log("},
        {ui->btnSciLn, "ln("},
        {ui->btnSciRoot, QString(kSqrtChar) + "("},
        {ui->btnSciPi, QString(kPiChar)},
        {ui->btnSciEpsilon, "e"}
    };

    for (const auto &[btn, token] : valueButtons) {
        connect(btn, &QPushButton::clicked, this, [this, token]() {
            appendToken(token, false);
        });
    }

    // Operators (continue from the previous result right after '=')
    const std::vector<std::pair<QPushButton *, QString>> operatorButtons = {
        {ui->btnBasicAdd, "+"}, {ui->btnBasicSub, "-"},
        {ui->btnBasicMul, "*"}, {ui->btnBasicDiv, "/"},
        {ui->btnSciAdd, "+"},   {ui->btnSciSub, "-"},
        {ui->btnSciMul, "*"},   {ui->btnSciDiv, "/"},
        {ui->btnSciPower, "^"}, {ui->btnSciFactorial, "!"}
    };

    for (const auto &[btn, token] : operatorButtons) {
        connect(btn, &QPushButton::clicked, this, [this, token]() {
            appendToken(token, true);
        });
    }

    // Control buttons
    connect(ui->btnBasicClear, &QPushButton::clicked, this, &MainWindow::clearDisplay);
    connect(ui->btnSciClear,   &QPushButton::clicked, this, &MainWindow::clearDisplay);

    connect(ui->btnBasicDel,   &QPushButton::clicked, this, &MainWindow::deleteLast);
    connect(ui->btnSciDel,     &QPushButton::clicked, this, &MainWindow::deleteLast);

    connect(ui->btnBasicEqual, &QPushButton::clicked, this, &MainWindow::evaluateExpression);
    connect(ui->btnSciEqual,   &QPushButton::clicked, this, &MainWindow::evaluateExpression);

    // Allow pressing Enter inside the QLineEdit to calculate
    connect(ui->display, &QLineEdit::returnPressed, this, &MainWindow::evaluateExpression);
}

void MainWindow::appendToken(const QString &token, bool isOperator) {
    if (ui->display->text().startsWith("Error")) {
        ui->display->clear();
        justEvaluated = false;
    } else if (justEvaluated) {
        if (!isOperator) {
            ui->display->clear();
        }
        justEvaluated = false;
    }
    ui->display->insert(token);
}

void MainWindow::clearDisplay() {
    ui->display->clear();
    justEvaluated = false;
}

void MainWindow::deleteLast() {
    if (ui->display->text().startsWith("Error")) {
        ui->display->clear();
    } else {
        ui->display->backspace();
    }
    justEvaluated = false;
}

void MainWindow::evaluateExpression() {
    const QString expr = ui->display->text().trimmed();
    if (expr.isEmpty()) {
        return;
    }

    try {
        ExpressionParser parser(expr);
        double result = parser.parse();
        if (std::isnan(result) || std::isinf(result)) {
            ui->display->setText("Error");
        } else {
            // Avoid "-0" display quirk
            if (result == 0.0) result = 0.0;
            ui->display->setText(QString::number(result, 'g', 12));
        }
    } catch (const std::exception &ex) {
        ui->display->setText(QString("Error: %1").arg(ex.what()));
    }

    justEvaluated = true;
}