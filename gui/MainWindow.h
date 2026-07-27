#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>

class QCheckBox;
class QComboBox;
class QDateEdit;
class QDateTimeEdit;
class QLabel;
class QLineEdit;
class QPushButton;
class QStackedWidget;
class QTableWidget;

class MainWindow final : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

protected:
    void closeEvent(QCloseEvent *event) override;

private:
    struct CliResult {
        bool started{false};
        bool timedOut{false};
        bool normalExit{false};
        int exitCode{-1};
        QString output;

        bool succeeded() const {
            return started && !timedOut && normalExit && exitCode == 0;
        }
    };

    void buildUi();
    QWidget *buildLoginPage();
    QWidget *buildDashboardPage();
    QWidget *buildAddTaskCard();
    QWidget *buildTaskCard();
    void applyStyle();

    QString cliPath() const;
    CliResult runCli(const QStringList &arguments, int timeoutMs = 5000) const;
    void setBusy(bool busy, const QString &message = {});
    void showDashboard(const QString &username);
    void refreshTasks(const QStringList &arguments);
    bool populateTaskTable(const QString &output);

    void login();
    void logout();
    void addTask();
    void deleteSelectedTask();
    void refreshAll();
    void refreshToday();
    void refreshByDate();
    void updateReminderEnabled(bool enabled);

    QStackedWidget *pages_{};
    QWidget *loginPage_{};
    QWidget *dashboardPage_{};

    QLineEdit *usernameEdit_{};
    QLineEdit *passwordEdit_{};
    QPushButton *loginButton_{};
    QLabel *loginStatus_{};

    QLabel *welcomeLabel_{};
    QLabel *statusLabel_{};
    QTableWidget *taskTable_{};
    QDateEdit *filterDateEdit_{};

    QLineEdit *taskNameEdit_{};
    QDateTimeEdit *startTimeEdit_{};
    QComboBox *priorityCombo_{};
    QComboBox *typeCombo_{};
    QCheckBox *reminderCheck_{};
    QDateTimeEdit *reminderTimeEdit_{};
    QPushButton *addButton_{};

    QString currentUser_;
    bool backendConnected_{false};
};

#endif
