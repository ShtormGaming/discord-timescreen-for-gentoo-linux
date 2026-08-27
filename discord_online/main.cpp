#include <QApplication>
#include <QWidget>
#include <QLabel>
#include <QVBoxLayout>
#include <QTimer>
#include <QDateTime>
#include <QFile>
#include <QDir>
#include <QDebug>
#include <QFont>
#include <QProcess>
#include <QPixmap>
#include <QSvgRenderer>
#include <QPainter>
#include <QPalette>
#include <QCloseEvent>

#include <string>
#include <fstream>
#include <sstream>

static const QColor kBackground(0x31, 0x33, 0x38);
static const QColor kPanel(0x2b, 0x2d, 0x31);
static const QColor kAccent(0x58, 0x65, 0xf2);
static const QColor kGreen(0x23, 0xa5, 0x59);
static const QColor kGrey(0x80, 0x83, 0x89);
static const QColor kText(0xf2, 0xf3, 0xf5);
static const QColor kDim(0xb5, 0xba, 0xc1);

static std::string configPath()
{
    const char* home = getenv("HOME");
    std::string base = home ? home : ".";
    return base + "/.config/discord_online/data.json";
}

static std::string todayString()
{
    return QDate::currentDate().toString("yyyy-MM-dd").toStdString();
}

static bool isDiscordRunning()
{
    QProcess p;
    p.start("pgrep", {"-x", "Discord"});
    p.waitForFinished(2000);
    return p.exitCode() == 0;
}

static bool readState(long long& seconds, std::string& date)
{
    std::ifstream f(configPath());
    if (!f.is_open()) return false;

    std::stringstream ss;
    ss << f.rdbuf();
    std::string body = ss.str();

    auto extract = [&](const std::string& key) -> std::string {
        std::string k = "\"" + key + "\"";
        size_t pos = body.find(k);
        if (pos == std::string::npos) return "";
        pos = body.find(':', pos);
        if (pos == std::string::npos) return "";
        pos = body.find_first_of("0123456789\"", pos);
        if (pos == std::string::npos) return "";
        if (body[pos] == '"') {
            size_t end = body.find('"', pos + 1);
            if (end == std::string::npos) return "";
            return body.substr(pos + 1, end - pos - 1);
        }
        size_t start = pos;
        while (pos < body.size() && (isdigit(body[pos]))) ++pos;
        return body.substr(start, pos - start);
    };

    std::string s = extract("seconds");
    date = extract("date");
    if (s.empty()) return false;
    try { seconds = std::stoll(s); } catch (...) { return false; }
    return true;
}

static bool writeState(const long long& seconds, const std::string& date)
{
    QDir().mkpath(QString::fromStdString(configPath()).section('/', 0, -2));
    std::ofstream f(configPath(), std::ios::trunc);
    if (!f.is_open()) return false;
    f << "{\"date\":\"" << date << "\",\"seconds\":" << seconds << "}";
    return true;
}

class OnlineWindow : public QWidget
{
    Q_OBJECT

public:
    OnlineWindow() : QWidget(nullptr)
    {
        setWindowTitle("Discord Online");
        setFixedSize(340, 430);

        QPalette pal = palette();
        pal.setColor(QPalette::Window, kBackground);
        setPalette(pal);
        setAutoFillBackground(true);

        m_logo = new QLabel(this);
        m_logo->setFixedSize(110, 110);
        m_logo->setAlignment(Qt::AlignCenter);

        m_status = new QLabel(this);
        m_status->setAlignment(Qt::AlignCenter);
        m_status->setStyleSheet("font-size: 14px;");

        m_timerLabel = new QLabel(this);
        m_timerLabel->setAlignment(Qt::AlignCenter);
        m_timerLabel->setStyleSheet("font-size: 58px; font-weight: bold; color: " + kText.name() + ";");
        QFont mono = m_timerLabel->font();
        mono.setStyleHint(QFont::Monospace);
        m_timerLabel->setFont(mono);

        m_minutesLabel = new QLabel(this);
        m_minutesLabel->setAlignment(Qt::AlignCenter);
        m_minutesLabel->setStyleSheet("font-size: 20px; color: " + kDim.name() + ";");

        m_totalLabel = new QLabel(this);
        m_totalLabel->setAlignment(Qt::AlignCenter);
        m_totalLabel->setStyleSheet("font-size: 13px; color: " + kGrey.name() + ";");

        QVBoxLayout* lay = new QVBoxLayout(this);
        lay->setContentsMargins(24, 30, 24, 24);
        lay->setSpacing(6);
        lay->addWidget(m_logo, 0, Qt::AlignHCenter);
        lay->addSpacing(16);
        lay->addWidget(m_status);
        lay->addSpacing(10);
        lay->addWidget(m_timerLabel);
        lay->addWidget(m_minutesLabel);
        lay->addStretch();
        lay->addWidget(m_totalLabel);

        loadLogo();

        readState(m_seconds, m_date);
        std::string cur = todayString();
        if (m_date.empty() || m_date != cur) {
            m_seconds = 0;
            m_date = cur;
            writeState(m_seconds, m_date);
        }

        m_tick = new QTimer(this);
        m_tick->setInterval(1000);
        connect(m_tick, &QTimer::timeout, this, &OnlineWindow::onTick);
        m_tick->start();

        m_saveCount = 0;
        onTick();
        updateUi();
    }

private slots:
    void onTick()
    {
        std::string cur = todayString();
        if (cur != m_date) {
            m_seconds = 0;
            m_date = cur;
            m_saveCount = 5;
        }

        bool running = isDiscordRunning();
        if (running) ++m_seconds;

        m_running = running;
        updateUi();

        if (++m_saveCount >= 5) {
            m_saveCount = 0;
            writeState(m_seconds, m_date);
        }
    }

private:
    void updateUi()
    {
        long long h = m_seconds / 3600;
        long long mi = (m_seconds % 3600) / 60;
        long long s = m_seconds % 60;

        char buf[16];
        snprintf(buf, sizeof(buf), "%02lld:%02lld:%02lld", h, mi, s);
        m_timerLabel->setText(buf);

        long long mins = m_seconds / 60;
        m_minutesLabel->setText(QString("%1 мин").arg(mins));

        m_totalLabel->setText(QString("сегодня Discord открыт %1 ч %2 мин")
                              .arg(h).arg(mi));

        if (m_running) {
            m_status->setText("Discord онлайн");
            m_status->setStyleSheet("font-size: 14px; font-weight: bold; color: " + kGreen.name() + ";");
        } else {
            m_status->setText("Discord оффлайн");
            m_status->setStyleSheet("font-size: 14px; color: " + kGrey.name() + ";");
        }
    }

    void loadLogo()
    {
        QString path = QApplication::applicationDirPath() + "/discord_logo.svg";
        QFile f(path);
        QString svg;
        if (f.open(QIODevice::ReadOnly)) {
            svg = QString::fromUtf8(f.readAll());
            f.close();
        }

        if (!svg.isEmpty()) {
            QSvgRenderer renderer;
            if (renderer.load(svg.toUtf8())) {
                QPixmap pm(m_logo->size());
                pm.fill(Qt::transparent);
                QPainter p(&pm);
                renderer.render(&p);
                p.end();
                m_logo->setPixmap(pm);
                return;
            }
        }

        m_logo->setText("D");
        m_logo->setStyleSheet("font-size: 70px; font-weight: bold; color: white; background-color: " + kAccent.name() + "; border-radius: 55px;");
    }

    void closeEvent(QCloseEvent* e) override
    {
        writeState(m_seconds, m_date);
        e->accept();
    }

    QLabel* m_logo;
    QLabel* m_status;
    QLabel* m_timerLabel;
    QLabel* m_minutesLabel;
    QLabel* m_totalLabel;
    QTimer* m_tick;
    long long m_seconds = 0;
    std::string m_date;
    bool m_running = false;
    int m_saveCount = 0;
};

#include "main.moc"

int main(int argc, char** argv)
{
    QApplication app(argc, argv);
    OnlineWindow w;
    w.show();
    return app.exec();
}
