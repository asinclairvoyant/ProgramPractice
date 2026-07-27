#include "MainWindow.h"

#include <QApplication>
#include <QCheckBox>
#include <QCloseEvent>
#include <QComboBox>
#include <QDateEdit>
#include <QDateTimeEdit>
#include <QDir>
#include <QFileInfo>
#include <QFormLayout>
#include <QFrame>
#include <QGridLayout>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QProcess>
#include <QPushButton>
#include <QRegularExpression>
#include <QStackedWidget>
#include <QTableWidget>
#include <QTimer>
#include <QVBoxLayout>

namespace {

QFrame *makeCard(QWidget *parent = nullptr) {
    auto *card = new QFrame(parent);
    card->setObjectName("card");
    card->setFrameShape(QFrame::NoFrame);
    return card;
}

QLabel *makeTitle(const QString &text, QWidget *parent = nullptr) {
    auto *label = new QLabel(text, parent);
    label->setObjectName("sectionTitle");
    return label;
}

QString dateArgument(const QDate &date) {
    return QStringLiteral("%1y/%2/%3")
        .arg(date.year())
        .arg(date.month())
        .arg(date.day());
}

QString timeArgument(const QTime &time) {
    return QStringLiteral("%1:%2")
        .arg(time.hour())
        .arg(time.minute(), 2, 10, QLatin1Char('0'));
}

} // namespace

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent) {
    buildUi();
    applyStyle();
    resize(1120, 720);
    setMinimumSize(940, 620);
    setWindowTitle(tr("Calender - 日程管理"));
}

void MainWindow::buildUi() {
    pages_ = new QStackedWidget(this);
    loginPage_ = buildLoginPage();
    dashboardPage_ = buildDashboardPage();
    pages_->addWidget(loginPage_);
    pages_->addWidget(dashboardPage_);
    setCentralWidget(pages_);
}

QWidget *MainWindow::buildLoginPage() {
    auto *page = new QWidget(this);
    page->setObjectName("loginPage");

    auto *outer = new QVBoxLayout(page);
    outer->setContentsMargins(80, 70, 80, 70);
    outer->addStretch();

    auto *card = makeCard(page);
    card->setMaximumWidth(480);
    auto *cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(42, 38, 42, 38);
    cardLayout->setSpacing(18);

    auto *brand = new QLabel(tr("CALENDER"), card);
    brand->setObjectName("brand");
    auto *subtitle = new QLabel(tr("简单、专注的多用户日程管理"), card);
    subtitle->setObjectName("muted");

    usernameEdit_ = new QLineEdit(card);
    usernameEdit_->setPlaceholderText(tr("用户名"));
    usernameEdit_->setClearButtonEnabled(true);

    passwordEdit_ = new QLineEdit(card);
    passwordEdit_->setPlaceholderText(tr("密码"));
    passwordEdit_->setEchoMode(QLineEdit::Password);

    loginButton_ = new QPushButton(tr("登录 / 首次注册"), card);
    loginButton_->setObjectName("primaryButton");
    loginButton_->setMinimumHeight(44);

    loginStatus_ = new QLabel(tr("首次使用的用户名会自动创建账户"), card);
    loginStatus_->setObjectName("muted");
    loginStatus_->setWordWrap(true);

    cardLayout->addWidget(brand);
    cardLayout->addWidget(subtitle);
    cardLayout->addSpacing(8);
    cardLayout->addWidget(usernameEdit_);
    cardLayout->addWidget(passwordEdit_);
    cardLayout->addWidget(loginButton_);
    cardLayout->addWidget(loginStatus_);

    auto *row = new QHBoxLayout;
    row->addStretch();
    row->addWidget(card);
    row->addStretch();
    outer->addLayout(row);
    outer->addStretch();

    connect(loginButton_, &QPushButton::clicked, this, &MainWindow::login);
    connect(passwordEdit_, &QLineEdit::returnPressed, this, &MainWindow::login);
    return page;
}

QWidget *MainWindow::buildDashboardPage() {
    auto *page = new QWidget(this);
    auto *root = new QVBoxLayout(page);
    root->setContentsMargins(28, 22, 28, 24);
    root->setSpacing(18);

    auto *header = new QHBoxLayout;
    auto *brand = new QLabel(tr("CALENDER"), page);
    brand->setObjectName("brandSmall");
    welcomeLabel_ = new QLabel(page);
    welcomeLabel_->setObjectName("muted");
    auto *logoutButton = new QPushButton(tr("退出账户"), page);
    logoutButton->setObjectName("ghostButton");
    header->addWidget(brand);
    header->addSpacing(12);
    header->addWidget(welcomeLabel_);
    header->addStretch();
    header->addWidget(logoutButton);

    auto *content = new QHBoxLayout;
    content->setSpacing(18);
    content->addWidget(buildAddTaskCard(), 0);
    content->addWidget(buildTaskCard(), 1);

    statusLabel_ = new QLabel(tr("就绪"), page);
    statusLabel_->setObjectName("status");

    root->addLayout(header);
    root->addLayout(content, 1);
    root->addWidget(statusLabel_);

    connect(logoutButton, &QPushButton::clicked, this, &MainWindow::logout);
    return page;
}

QWidget *MainWindow::buildAddTaskCard() {
    auto *card = makeCard(this);
    card->setMinimumWidth(310);
    card->setMaximumWidth(360);
    auto *layout = new QVBoxLayout(card);
    layout->setContentsMargins(24, 24, 24, 24);
    layout->setSpacing(14);

    layout->addWidget(makeTitle(tr("添加日程"), card));

    auto *form = new QFormLayout;
    form->setLabelAlignment(Qt::AlignLeft);
    form->setVerticalSpacing(12);

    taskNameEdit_ = new QLineEdit(card);
    taskNameEdit_->setPlaceholderText(tr("例如：course_demo"));

    startTimeEdit_ = new QDateTimeEdit(QDateTime::currentDateTime().addSecs(3600), card);
    startTimeEdit_->setCalendarPopup(true);
    startTimeEdit_->setDisplayFormat(QStringLiteral("yyyy-MM-dd HH:mm"));

    priorityCombo_ = new QComboBox(card);
    priorityCombo_->addItems({tr("低"), tr("中"), tr("高")});
    priorityCombo_->setCurrentIndex(1);

    typeCombo_ = new QComboBox(card);
    typeCombo_->addItems({tr("学习"), tr("娱乐"), tr("生活")});

    reminderCheck_ = new QCheckBox(tr("设置提醒"), card);
    reminderCheck_->setToolTip(tr("勾选后可以设置提醒日期和时间"));
    reminderCheck_->setCursor(Qt::PointingHandCursor);
    reminderTimeEdit_ = new QDateTimeEdit(QDateTime::currentDateTime().addSecs(1800), card);
    reminderTimeEdit_->setCalendarPopup(true);
    reminderTimeEdit_->setDisplayFormat(QStringLiteral("yyyy-MM-dd HH:mm"));
    reminderTimeEdit_->setEnabled(false);

    form->addRow(tr("名称"), taskNameEdit_);
    form->addRow(tr("开始时间"), startTimeEdit_);
    form->addRow(tr("优先级"), priorityCombo_);
    form->addRow(tr("类型"), typeCombo_);
    form->addRow(reminderCheck_);
    form->addRow(tr("提醒时间"), reminderTimeEdit_);

    addButton_ = new QPushButton(tr("添加任务"), card);
    addButton_->setObjectName("primaryButton");
    addButton_->setMinimumHeight(42);

    auto *hint = new QLabel(tr("提示：当前协议不支持任务名中的空格，界面会自动替换为下划线。"), card);
    hint->setObjectName("muted");
    hint->setWordWrap(true);

    layout->addLayout(form);
    layout->addWidget(addButton_);
    layout->addWidget(hint);
    layout->addStretch();

    connect(reminderCheck_, &QCheckBox::toggled,
            this, &MainWindow::updateReminderEnabled);
    connect(addButton_, &QPushButton::clicked, this, &MainWindow::addTask);
    return card;
}

QWidget *MainWindow::buildTaskCard() {
    auto *card = makeCard(this);
    auto *layout = new QVBoxLayout(card);
    layout->setContentsMargins(22, 22, 22, 22);
    layout->setSpacing(14);

    auto *top = new QHBoxLayout;
    top->addWidget(makeTitle(tr("我的日程"), card));
    top->addStretch();

    auto *allButton = new QPushButton(tr("全部"), card);
    auto *todayButton = new QPushButton(tr("今天"), card);
    filterDateEdit_ = new QDateEdit(QDate::currentDate(), card);
    filterDateEdit_->setCalendarPopup(true);
    filterDateEdit_->setDisplayFormat(QStringLiteral("yyyy-MM-dd"));
    auto *dateButton = new QPushButton(tr("按日期"), card);

    top->addWidget(allButton);
    top->addWidget(todayButton);
    top->addWidget(filterDateEdit_);
    top->addWidget(dateButton);

    taskTable_ = new QTableWidget(card);
    taskTable_->setColumnCount(7);
    taskTable_->setHorizontalHeaderLabels(
        {tr("ID"), tr("名称"), tr("开始日期"), tr("时间"),
         tr("优先级"), tr("类型"), tr("提醒")});
    taskTable_->setSelectionBehavior(QAbstractItemView::SelectRows);
    taskTable_->setSelectionMode(QAbstractItemView::SingleSelection);
    taskTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    taskTable_->setAlternatingRowColors(true);
    taskTable_->verticalHeader()->setVisible(false);
    taskTable_->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    taskTable_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    taskTable_->horizontalHeader()->setSectionResizeMode(6, QHeaderView::Stretch);

    auto *bottom = new QHBoxLayout;
    auto *deleteButton = new QPushButton(tr("删除选中任务"), card);
    deleteButton->setObjectName("dangerButton");
    auto *refreshButton = new QPushButton(tr("刷新"), card);
    bottom->addWidget(deleteButton);
    bottom->addStretch();
    bottom->addWidget(refreshButton);

    layout->addLayout(top);
    layout->addWidget(taskTable_, 1);
    layout->addLayout(bottom);

    connect(allButton, &QPushButton::clicked, this, &MainWindow::refreshAll);
    connect(todayButton, &QPushButton::clicked, this, &MainWindow::refreshToday);
    connect(dateButton, &QPushButton::clicked, this, &MainWindow::refreshByDate);
    connect(refreshButton, &QPushButton::clicked, this, &MainWindow::refreshAll);
    connect(deleteButton, &QPushButton::clicked,
            this, &MainWindow::deleteSelectedTask);
    return card;
}

void MainWindow::applyStyle() {
    setStyleSheet(QStringLiteral(R"(
        QMainWindow, QWidget {
            background: #f4f7fb;
            color: #172033;
        }
        #loginPage {
            background: #eaf1fb;
        }
        #card {
            background: white;
            border: 1px solid #dce4ef;
            border-radius: 14px;
        }
        #brand {
            color: #2563eb;
            font-size: 30px;
            font-weight: 800;
            letter-spacing: 2px;
        }
        #brandSmall {
            color: #2563eb;
            font-size: 20px;
            font-weight: 800;
            letter-spacing: 1px;
        }
        #sectionTitle {
            font-size: 19px;
            font-weight: 700;
        }
        #muted {
            color: #64748b;
        }
        #status {
            color: #475569;
            padding-left: 4px;
        }
        QLineEdit, QDateEdit, QDateTimeEdit, QComboBox {
            min-height: 34px;
            padding: 2px 9px;
            background: #f8fafc;
            border: 1px solid #cbd5e1;
            border-radius: 7px;
        }
        QLineEdit:focus, QDateEdit:focus, QDateTimeEdit:focus, QComboBox:focus {
            border: 1px solid #2563eb;
        }
        QCheckBox {
            min-height: 30px;
            spacing: 9px;
            color: #172033;
        }
        QCheckBox::indicator {
            width: 18px;
            height: 18px;
        }
        QPushButton {
            min-height: 32px;
            padding: 2px 13px;
            border: 1px solid #cbd5e1;
            border-radius: 7px;
            background: #f8fafc;
        }
        QPushButton:hover {
            background: #eef2f7;
        }
        #primaryButton {
            color: white;
            background: #2563eb;
            border-color: #2563eb;
            font-weight: 700;
        }
        #primaryButton:hover {
            background: #1d4ed8;
        }
        #dangerButton {
            color: #b91c1c;
            background: #fff1f2;
            border-color: #fecdd3;
        }
        #ghostButton {
            background: transparent;
        }
        QTableWidget {
            background: white;
            alternate-background-color: #f8fafc;
            border: 1px solid #e2e8f0;
            border-radius: 8px;
            gridline-color: #e2e8f0;
            selection-background-color: #dbeafe;
            selection-color: #172033;
        }
        QHeaderView::section {
            background: #eef2f7;
            padding: 8px;
            border: none;
            border-right: 1px solid #dce4ef;
            font-weight: 700;
        }
    )"));
}

QString MainWindow::cliPath() const {
#ifdef Q_OS_WIN
    const QString executable = QStringLiteral("calender.exe");
#else
    const QString executable = QStringLiteral("calender");
#endif
    return QDir(QCoreApplication::applicationDirPath()).filePath(executable);
}

MainWindow::CliResult MainWindow::runCli(
    const QStringList &arguments, int timeoutMs) const {
    CliResult result;
    QProcess process;
    process.setProgram(cliPath());
    process.setArguments(arguments);
    process.setWorkingDirectory(QCoreApplication::applicationDirPath());
    process.setProcessChannelMode(QProcess::MergedChannels);
    process.start();
    if (!process.waitForStarted(2000)) {
        result.output = tr("无法启动后台命令：%1").arg(process.errorString());
        return result;
    }
    result.started = true;
    if (!process.waitForFinished(timeoutMs)) {
        result.timedOut = true;
        process.kill();
        process.waitForFinished(1000);
        result.output = tr("后台命令超时");
        return result;
    }
    result.normalExit = process.exitStatus() == QProcess::NormalExit;
    result.exitCode = process.exitCode();
    result.output = QString::fromLocal8Bit(process.readAll()).trimmed();
    return result;
}

void MainWindow::setBusy(bool busy, const QString &message) {
    loginButton_->setEnabled(!busy);
    addButton_->setEnabled(!busy);
    if (busy) {
        if (QApplication::overrideCursor()) {
            QApplication::changeOverrideCursor(Qt::WaitCursor);
        } else {
            QApplication::setOverrideCursor(Qt::WaitCursor);
        }
    } else {
        while (QApplication::overrideCursor()) {
            QApplication::restoreOverrideCursor();
        }
    }
    if (!message.isEmpty()) {
        if (pages_->currentWidget() == loginPage_) {
            loginStatus_->setText(message);
        } else {
            statusLabel_->setText(message);
        }
    }
}

void MainWindow::login() {
    const QString username = usernameEdit_->text().trimmed();
    const QString password = passwordEdit_->text();
    if (username.isEmpty() || password.isEmpty()) {
        loginStatus_->setText(tr("请输入用户名和密码"));
        return;
    }
    if (username.contains(QRegularExpression(QStringLiteral(R"(\s)")))) {
        loginStatus_->setText(tr("用户名不能包含空格"));
        return;
    }

    setBusy(true, tr("正在启动后台并验证账户…"));
    const QString executable = cliPath();
    if (!QFileInfo::exists(executable)) {
        setBusy(false, tr("找不到 calender 后台程序，请先构建整个项目"));
        return;
    }

    const CliResult activeUserResult =
        runCli({QStringLiteral("user")}, 1200);
    const QString &activeUser = activeUserResult.output;
    if (activeUser.contains(QStringLiteral("Current user is ["))) {
        setBusy(false);
        if (activeUser.contains(
                QStringLiteral("[") + username + QStringLiteral("]"))) {
            currentUser_ = username;
            backendConnected_ = true;
            passwordEdit_->clear();
            showDashboard(username);
        } else {
            loginStatus_->setText(
                tr("已有其他账户的后台正在运行，请先退出该账户后再登录。\n%1")
                    .arg(activeUser));
        }
        return;
    }

    QProcess::startDetached(
        executable,
        {QStringLiteral("run"), username, password},
        QCoreApplication::applicationDirPath());

    QTimer::singleShot(900, this, [this, username] {
        const CliResult command = runCli({QStringLiteral("user")});
        const QString &reply = command.output;
        setBusy(false);
        if (command.succeeded()
            && reply.contains(
                QStringLiteral("[") + username + QStringLiteral("]"))) {
            currentUser_ = username;
            backendConnected_ = true;
            passwordEdit_->clear();
            showDashboard(username);
        } else {
            loginStatus_->setText(
                tr("登录失败：请检查密码，或确认端口7777未被其他账户占用。\n%1")
                    .arg(reply));
        }
    });
}

void MainWindow::showDashboard(const QString &username) {
    welcomeLabel_->setText(tr("当前账户：%1").arg(username));
    pages_->setCurrentWidget(dashboardPage_);
    refreshAll();
}

void MainWindow::logout() {
    if (backendConnected_) {
        runCli({QStringLiteral("quit")});
    }
    backendConnected_ = false;
    currentUser_.clear();
    taskTable_->setRowCount(0);
    pages_->setCurrentWidget(loginPage_);
    loginStatus_->setText(tr("已安全退出。首次使用的用户名会自动创建账户"));
}

void MainWindow::addTask() {
    QString name = taskNameEdit_->text().trimmed();
    if (name.isEmpty()) {
        QMessageBox::warning(this, tr("缺少信息"), tr("请输入任务名称。"));
        return;
    }
    name.replace(QRegularExpression(QStringLiteral(R"(\s+)")), QStringLiteral("_"));

    static const QStringList priorities{
        QStringLiteral("Low"), QStringLiteral("Mid"), QStringLiteral("High")};
    static const QStringList types{
        QStringLiteral("Study"), QStringLiteral("Entertainment"), QStringLiteral("Life")};

    const QDateTime start = startTimeEdit_->dateTime();
    QStringList arguments{
        QStringLiteral("addtask"),
        name,
        dateArgument(start.date()),
        timeArgument(start.time()),
        priorities.at(priorityCombo_->currentIndex()),
        types.at(typeCombo_->currentIndex())
    };
    if (reminderCheck_->isChecked()) {
        const QDateTime reminder = reminderTimeEdit_->dateTime();
        arguments << dateArgument(reminder.date()) << timeArgument(reminder.time());
    }

    setBusy(true, tr("正在添加任务…"));
    const CliResult command = runCli(arguments);
    setBusy(false, command.output);
    if (command.succeeded()
        && command.output.contains(QStringLiteral("Successfully added"))) {
        taskNameEdit_->clear();
        refreshAll();
    } else {
        QMessageBox::warning(this, tr("添加失败"), command.output);
    }
}

void MainWindow::deleteSelectedTask() {
    const int row = taskTable_->currentRow();
    if (row < 0) {
        QMessageBox::information(this, tr("请选择任务"), tr("请先在表格中选择一行。"));
        return;
    }
    const QString id = taskTable_->item(row, 0)->text();
    const QString name = taskTable_->item(row, 1)->text();
    if (QMessageBox::question(
            this, tr("确认删除"),
            tr("确定删除任务 #%1「%2」吗？").arg(id, name))
        != QMessageBox::Yes) {
        return;
    }

    setBusy(true, tr("正在删除任务…"));
    const CliResult command = runCli({QStringLiteral("deltask"), id});
    setBusy(false, command.output);
    if (command.succeeded()
        && command.output.contains(QStringLiteral("Deleted 1 task"))) {
        refreshAll();
    } else {
        QMessageBox::warning(this, tr("删除失败"), command.output);
    }
}

void MainWindow::refreshAll() {
    refreshTasks({QStringLiteral("showtask")});
}

void MainWindow::refreshToday() {
    refreshTasks({QStringLiteral("showtask"), QStringLiteral("today")});
}

void MainWindow::refreshByDate() {
    refreshTasks(
        {QStringLiteral("showtask"), dateArgument(filterDateEdit_->date())});
}

void MainWindow::refreshTasks(const QStringList &arguments) {
    setBusy(true, tr("正在读取日程…"));
    const CliResult command = runCli(arguments);
    if (!command.succeeded()) {
        const QString message =
            tr("读取日程失败，已保留当前列表。\n%1").arg(command.output);
        setBusy(false, message);
        QMessageBox::warning(this, tr("读取失败"), message);
        return;
    }
    if (!populateTaskTable(command.output)) {
        const QString message =
            tr("后台返回了无法识别的数据，已保留当前列表。\n%1")
                .arg(command.output);
        setBusy(false, message);
        QMessageBox::warning(this, tr("数据格式异常"), message);
        return;
    }
    setBusy(false, tr("已加载 %1 条任务").arg(taskTable_->rowCount()));
}

bool MainWindow::populateTaskTable(const QString &output) {
    const QRegularExpression pattern(
        QStringLiteral(
            R"(^ID:\s*(\d+)\s*,\s*Name:\s*(.*?)\s*,\s*Start Time:\s*(\d{4}-\d{2}-\d{2})\s+(\d{2}:\d{2})\s*,\s*Priority:\s*(\w+)\s*,\s*Type:\s*(\w+)\s*,\s*RemindTime:\s*(.*)$)"));

    const QString normalized = output.trimmed();
    static const QStringList emptyResults{
        QStringLiteral("No event added."),
        QStringLiteral("No event today."),
        QStringLiteral("No task in this day.")
    };
    if (emptyResults.contains(normalized)) {
        taskTable_->setRowCount(0);
        return true;
    }

    QList<QStringList> rows;
    const QStringList lines = output.split(QLatin1Char('\n'), Qt::SkipEmptyParts);
    for (const QString &rawLine : lines) {
        const auto match = pattern.match(rawLine.trimmed());
        if (!match.hasMatch()) {
            return false;
        }
        QStringList values;
        for (int column = 0; column < 7; ++column) {
            values.append(match.captured(column + 1).trimmed());
        }
        rows.append(values);
    }
    if (rows.isEmpty()) {
        return false;
    }

    taskTable_->setRowCount(0);
    for (const QStringList &values : rows) {
        const int row = taskTable_->rowCount();
        taskTable_->insertRow(row);
        for (int column = 0; column < 7; ++column) {
            auto *item = new QTableWidgetItem(values.at(column));
            if (column == 0) {
                item->setTextAlignment(Qt::AlignCenter);
            }
            taskTable_->setItem(row, column, item);
        }
    }
    return true;
}

void MainWindow::updateReminderEnabled(bool enabled) {
    reminderTimeEdit_->setEnabled(enabled);
    if (enabled && reminderTimeEdit_->dateTime() <= QDateTime::currentDateTime()) {
        reminderTimeEdit_->setDateTime(QDateTime::currentDateTime().addSecs(1800));
    }
}

void MainWindow::closeEvent(QCloseEvent *event) {
    if (backendConnected_) {
        runCli({QStringLiteral("quit")}, 2000);
    }
    event->accept();
}
