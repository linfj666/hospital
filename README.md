# hospital — 实验3 医院诊疗系统（Qt SQL + View/Model）

Qt Widgets 单窗口应用，用 **QStackedWidget** 做页面切换，用 **Qt SQL（SQLite）** 存数据，
用 **QSqlTableModel + QTableView** 显示患者列表，用 **自定义代理** 编辑性别列。

## 环境

| 项 | 值 |
|---|---|
| Qt | 6.11.2（mingw_64），`D:\soft\Qt\6.11.2\mingw_64` |
| 编译器 | MinGW-w64 GCC 13.1.0 |
| 数据库 | SQLite（Qt 自带 `qsqlite` 驱动，免安装） |
| 构建 | qmake + mingw32-make |

> 说明：实验指导书写的 Qt 6.7.3、Navicat + MySQL；本机 Qt 安装**不带 QMYSQL 驱动**，
> 所以改用 SQLite（同样属于 Qt SQL 模块，QSqlDatabase / QSqlQuery / QSqlTableModel 用法完全一致），
> 建表用 `db.sql` 脚本，程序启动时也会自动执行。

## 构建与运行

Qt Creator：打开 `hospital.pro` → 选择 `Desktop_Qt_6_11_2_MinGW_64_bit` → Ctrl+R。

命令行：

```powershell
$env:Path = 'D:\soft\Qt\6.11.2\mingw_64\bin;D:\soft\Qt\Tools\mingw1310_64\bin;' + $env:Path
mkdir build; cd build
qmake ..\hospital.pro -spec win32-g++ "CONFIG+=debug"
mingw32-make -j8
.\debug\hospital.exe
```

首次运行会在 exe 同目录生成 `hospital.db` 并写入初始数据（admin / 123456）。

## 功能

- **登录**：用户名 + 密码（预处理语句查库），错误凭据有明确提示；空输入拦截；支持注册新账号。
- **页面切换**：登录页 → 欢迎页（科室 / 医生 / 患者三个入口）→ 患者管理页 / 通用查询页。
- **患者列表**：`QSqlTableModel` 绑定 `Patient` 表，表头中文，整行选中、只读展示。
- **查询**：按姓名 / 身份证 / 病历号模糊查询（`setFilter` + `LIKE`），无结果有状态栏提示。
- **添加 / 修改**：`PatientDialog` 表单，必填校验（病历号、姓名、身份证 18 位、手机号 11 位），
  写库后立即刷新表格；主键/唯一约束冲突会弹数据库原始错误。
- **删除**：先确认（默认按钮是"否"），确认后删除并刷新。
- **自定义代理**：`SexDelegate` 让性别列显示"女/男"下拉框。
- **通用查询**：只允许 `SELECT`，结果用 `QSqlQueryModel` 展示。
- **开发者信息**：状态栏右侧显示 `2024414300110  林福佳`。
- **科室管理（选做）**：完整增删改查（`CrudPage` + `RecordDialog` 通用实现）。
- **医生管理（选做）**：完整增删改查，"所属科室"用下拉框选（列表里 JOIN 显示科室名）。
- **操作记录（选做）**：登录、患者增删改、科室/医生增删改都会写入 `History` 表；
  操作记录页只读展示（按时间倒序），支持按用户/操作内容过滤。
- 初始数据：5 个科室、6 位医生、**15 位患者**。

## 目录结构

```
hospital/
├── hospital.pro
├── main.cpp                 入口：先打开数据库，失败弹框退出
├── database.h/.cpp          数据库单例（建表 + 初始数据 15 位患者 + 连接管理）
├── mainwindow.h/.cpp/.ui    页面切换、登录、患者增删改查、通用查询、选做页装配
├── patientdialog.h/.cpp/.ui 患者信息表单（新增/修改共用，带校验）
├── sexdelegate.h/.cpp       性别列自定义代理（显示 + 下拉编辑）
├── crudpage.h/.cpp          通用列表页（工具栏 + 表格 + 增删改查），科室/医生/记录三页复用
├── recorddialog.h/.cpp      通用录入对话框（按字段描述自动生成表单，科室/医生复用）
├── db.sql                   建表脚本 + 初始数据（与代码内一致，供报告使用）
└── .gitignore
```

## 数据库表

| 表 | 用途 | 关键字段 |
|---|---|---|
| `User` | 登录账号 | `USERNAME` 唯一、`PASSWORD` |
| `Patient` | 患者主表 | `ID` 主键、`ID_CARD` 唯一 |
| `Department` / `Doctor` | 选做：科室 / 医生 | `Doctor.DEPARTMENT_ID` 关联科室 |
| `History` | 选做：操作记录 | `USER_ID`、`EVENT`、`TIMESTAMP` |

## 已知限制

- 密码明文存储（实验环境；真实项目应存哈希）。
- 只支持 SQLite；若要用 MySQL，需要自行编译 `qsqlmysql` 驱动。
- 操作记录只写不删（没有"清空日志"按钮）；记录量很大时可加分页。
- 患者删除是物理删除，没有做软删除/回收站。
- 未做用户权限分级（admin 与普通用户看到的功能一样）。
