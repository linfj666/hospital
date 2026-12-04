#include "database.h"

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QSqlError>
#include <QSqlQuery>

namespace {

// 建表语句与初始数据（与工程目录下的 db.sql 保持一致，便于写报告）
const char *const kSchema[] = {
    "CREATE TABLE IF NOT EXISTS User("
    " ID TEXT PRIMARY KEY,"
    " FULLNAME TEXT NOT NULL,"
    " USERNAME TEXT NOT NULL UNIQUE,"
    " PASSWORD TEXT NOT NULL)",

    "CREATE TABLE IF NOT EXISTS Patient("
    " ID TEXT PRIMARY KEY,"
    " ID_CARD TEXT NOT NULL UNIQUE,"
    " NAME TEXT NOT NULL,"
    " SEX INTEGER NOT NULL DEFAULT 0,"
    " DOB TEXT,"
    " HEIGHT REAL DEFAULT 0,"
    " WEIGHT REAL DEFAULT 0,"
    " MOBILEPHONE TEXT,"
    " AGE INTEGER,"
    " CREATEDTIMESTAMP TEXT DEFAULT (datetime('now','localtime')))",

    "CREATE TABLE IF NOT EXISTS Department("
    " ID TEXT PRIMARY KEY, NAME TEXT NOT NULL)",

    "CREATE TABLE IF NOT EXISTS Doctor("
    " ID TEXT PRIMARY KEY,"
    " EMPLOYEEENO TEXT UNIQUE,"
    " NAME TEXT NOT NULL,"
    " DEPARTMENT_ID TEXT)",

    "CREATE TABLE IF NOT EXISTS History("
    " ID TEXT PRIMARY KEY,"
    " USER_ID TEXT,"
    " EVENT TEXT,"
    " TIMESTAMP TEXT DEFAULT (datetime('now','localtime')))",

    "INSERT OR IGNORE INTO User VALUES('U001','林福佳','admin','123456')",
    "INSERT OR IGNORE INTO Department VALUES('D001','内科'),('D002','外科'),('D003','儿科'),"
    "('D004','骨科'),('D005','影像科')",
    "INSERT OR IGNORE INTO Doctor VALUES('DR001','E1001','王医生','D001')",
    "INSERT OR IGNORE INTO Doctor VALUES('DR002','E1002','李医生','D002')",
    "INSERT OR IGNORE INTO Doctor VALUES('DR003','E1003','张医生','D003')",
    "INSERT OR IGNORE INTO Doctor VALUES('DR004','E1004','赵医生','D004')",
    "INSERT OR IGNORE INTO Doctor VALUES('DR005','E1005','陈医生','D005')",
    "INSERT OR IGNORE INTO Doctor VALUES('DR006','E1006','周医生','D001')",
    "INSERT OR IGNORE INTO Patient VALUES('P2026001','440101199001011234','张三',1,"
    " '1990-01-01',175,70,'13800000001',36,datetime('now','localtime'))",
    "INSERT OR IGNORE INTO Patient VALUES('P2026002','440101199202022345','李四',0,"
    " '1992-02-02',162,55,'13800000002',34,datetime('now','localtime'))",
    "INSERT OR IGNORE INTO Patient VALUES('P2026003','440101198503033456','王五',1,"
    " '1985-03-03',178,80,'13800000003',41,datetime('now','localtime'))",
    "INSERT OR IGNORE INTO Patient VALUES('P2026004','440101199804044567','赵六',0,"
    " '1998-04-04',165,52,'13800000004',28,datetime('now','localtime'))",
    "INSERT OR IGNORE INTO Patient VALUES('P2026005','440101197905055678','陈七',1,"
    " '1979-05-05',172,68,'13800000005',47,datetime('now','localtime'))",
    "INSERT OR IGNORE INTO Patient VALUES('P2026006','440101200106066789','周八',0,"
    " '2001-06-06',160,50,'13800000006',25,datetime('now','localtime'))",
    "INSERT OR IGNORE INTO Patient VALUES('P2026007','440101196807077890','吴九',1,"
    " '1968-07-07',170,75,'13800000007',58,datetime('now','localtime'))",
    "INSERT OR IGNORE INTO Patient VALUES('P2026008','440101199508088901','郑十',0,"
    " '1995-08-08',168,58,'13800000008',31,datetime('now','localtime'))",
    "INSERT OR IGNORE INTO Patient VALUES('P2026009','440101198809099012','孙十一',1,"
    " '1988-09-09',180,85,'13800000009',38,datetime('now','localtime'))",
    "INSERT OR IGNORE INTO Patient VALUES('P2026010','440101199310100123','马十二',0,"
    " '1993-10-10',163,54,'13800000010',33,datetime('now','localtime'))",
    "INSERT OR IGNORE INTO Patient VALUES('P2026011','440101197511111123','朱十三',1,"
    " '1975-11-11',174,72,'13800000011',51,datetime('now','localtime'))",
    "INSERT OR IGNORE INTO Patient VALUES('P2026012','440101200012122123','胡十四',0,"
    " '2000-12-12',161,51,'13800000012',26,datetime('now','localtime'))",
    "INSERT OR IGNORE INTO Patient VALUES('P2026013','440101198201153123','高十五',1,"
    " '1982-01-15',176,78,'13800000013',44,datetime('now','localtime'))",
    "INSERT OR IGNORE INTO Patient VALUES('P2026014','440101199702164123','林十六',0,"
    " '1997-02-16',167,56,'13800000014',29,datetime('now','localtime'))",
    "INSERT OR IGNORE INTO Patient VALUES('P2026015','440101199103175123','何十七',1,"
    " '1991-03-17',173,70,'13800000015',35,datetime('now','localtime'))",

    nullptr
};

} // namespace

Database &Database::instance()
{
    static Database inst;   // 函数内 static：第一次调用时构造，线程安全
    return inst;
}

bool Database::open(const QString &file)
{
    if (m_db.isOpen())
        return true;

    m_filePath = file.isEmpty()
                     ? QCoreApplication::applicationDirPath() + QStringLiteral("/hospital.db")
                     : file;
    QDir().mkpath(QFileInfo(m_filePath).absolutePath());

    m_db = QSqlDatabase::contains(QStringLiteral("main"))
               ? QSqlDatabase::database(QStringLiteral("main"))
               : QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), QStringLiteral("main"));
    m_db.setDatabaseName(m_filePath);

    if (!m_db.open())
        return false;

    return ensureSchema();
}

void Database::close()
{
    if (m_db.isOpen())
        m_db.close();
}

QString Database::lastError() const
{
    return m_db.lastError().text();
}

bool Database::ensureSchema()
{
    QSqlQuery query(m_db);
    for (int i = 0; kSchema[i] != nullptr; ++i) {
        if (!query.exec(QString::fromUtf8(kSchema[i]))) {
            // 建表失败通常是文件被占用或权限问题，直接把错误抛给调用者
            qWarning("SQL 执行失败: %s", qPrintable(query.lastError().text()));
            return false;
        }
    }
    return true;
}
