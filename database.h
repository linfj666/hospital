#ifndef DATABASE_H
#define DATABASE_H

#include <QSqlDatabase>
#include <QString>

// 数据库单例：全程序只保留一个 QSqlDatabase 连接。
// 首次打开时会自动建表并写入初始数据，所以把 exe 拷到别的机器也能直接用。
class Database
{
public:
    static Database &instance();

    bool open(const QString &file = QString());
    void close();

    QSqlDatabase db() const { return m_db; }
    QString lastError() const;
    QString filePath() const { return m_filePath; }

private:
    Database() = default;
    Database(const Database &) = delete;
    Database &operator=(const Database &) = delete;

    bool ensureSchema();

    QSqlDatabase m_db;
    QString m_filePath;
};

#endif // DATABASE_H
