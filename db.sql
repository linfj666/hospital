-- 实验3 医院诊疗系统 · 数据库脚本（SQLite）
-- 说明：程序启动时也会自动执行同样的建表语句（见 database.cpp），
--       这个文件主要用于报告里"设计数据库表"这一节，以及用工具核对表结构。

CREATE TABLE IF NOT EXISTS User(
    ID       TEXT PRIMARY KEY,              -- 用户ID
    FULLNAME TEXT NOT NULL,                 -- 姓名
    USERNAME TEXT NOT NULL UNIQUE,          -- 登录名
    PASSWORD TEXT NOT NULL                  -- 密码（实验环境用明文）
);

CREATE TABLE IF NOT EXISTS Patient(
    ID               TEXT PRIMARY KEY,      -- 病历号
    ID_CARD          TEXT NOT NULL UNIQUE,  -- 身份证（18 位）
    NAME             TEXT NOT NULL,
    SEX              INTEGER NOT NULL DEFAULT 0,   -- 0=女 1=男
    DOB              TEXT,                  -- 出生日期 yyyy-MM-dd
    HEIGHT           REAL DEFAULT 0,
    WEIGHT           REAL DEFAULT 0,
    MOBILEPHONE      TEXT,
    AGE              INTEGER,
    CREATEDTIMESTAMP TEXT DEFAULT (datetime('now','localtime'))
);

CREATE TABLE IF NOT EXISTS Department(
    ID   TEXT PRIMARY KEY,
    NAME TEXT NOT NULL
);

CREATE TABLE IF NOT EXISTS Doctor(
    ID            TEXT PRIMARY KEY,
    EMPLOYEEENO   TEXT UNIQUE,
    NAME          TEXT NOT NULL,
    DEPARTMENT_ID TEXT
);

CREATE TABLE IF NOT EXISTS History(
    ID        TEXT PRIMARY KEY,
    USER_ID   TEXT,
    EVENT     TEXT,
    TIMESTAMP TEXT DEFAULT (datetime('now','localtime'))
);

-- 初始数据：5 个科室、6 位医生、15 位患者
INSERT OR IGNORE INTO User VALUES('U001','林福佳','admin','123456');

INSERT OR IGNORE INTO Department VALUES
 ('D001','内科'),('D002','外科'),('D003','儿科'),('D004','骨科'),('D005','影像科');

INSERT OR IGNORE INTO Doctor VALUES
 ('DR001','E1001','王医生','D001'),
 ('DR002','E1002','李医生','D002'),
 ('DR003','E1003','张医生','D003'),
 ('DR004','E1004','赵医生','D004'),
 ('DR005','E1005','陈医生','D005'),
 ('DR006','E1006','周医生','D001');

INSERT OR IGNORE INTO Patient VALUES
 ('P2026001','440101199001011234','张三',  1,'1990-01-01',175,70,'13800000001',36,datetime('now','localtime')),
 ('P2026002','440101199202022345','李四',  0,'1992-02-02',162,55,'13800000002',34,datetime('now','localtime')),
 ('P2026003','440101198503033456','王五',  1,'1985-03-03',178,80,'13800000003',41,datetime('now','localtime')),
 ('P2026004','440101199804044567','赵六',  0,'1998-04-04',165,52,'13800000004',28,datetime('now','localtime')),
 ('P2026005','440101197905055678','陈七',  1,'1979-05-05',172,68,'13800000005',47,datetime('now','localtime')),
 ('P2026006','440101200106066789','周八',  0,'2001-06-06',160,50,'13800000006',25,datetime('now','localtime')),
 ('P2026007','440101196807077890','吴九',  1,'1968-07-07',170,75,'13800000007',58,datetime('now','localtime')),
 ('P2026008','440101199508088901','郑十',  0,'1995-08-08',168,58,'13800000008',31,datetime('now','localtime')),
 ('P2026009','440101198809099012','孙十一',1,'1988-09-09',180,85,'13800000009',38,datetime('now','localtime')),
 ('P2026010','440101199310100123','马十二',0,'1993-10-10',163,54,'13800000010',33,datetime('now','localtime')),
 ('P2026011','440101197511111123','朱十三',1,'1975-11-11',174,72,'13800000011',51,datetime('now','localtime')),
 ('P2026012','440101200012122123','胡十四',0,'2000-12-12',161,51,'13800000012',26,datetime('now','localtime')),
 ('P2026013','440101198201153123','高十五',1,'1982-01-15',176,78,'13800000013',44,datetime('now','localtime')),
 ('P2026014','440101199702164123','林十六',0,'1997-02-16',167,56,'13800000014',29,datetime('now','localtime')),
 ('P2026015','440101199103175123','何十七',1,'1991-03-17',173,70,'13800000015',35,datetime('now','localtime'));
