# C语言学生成绩管理系统（双向链表）

## 项目概述
本项目是一个纯后端命令行系统，使用 C 语言和双向链表实现学生成绩管理，覆盖以下核心能力：

1. 学生记录增删改查（学号、姓名、课程、成绩）
2. 按学号升序排序（直接插入排序）
3. 按成绩降序排序（快速排序）
4. 成绩统计分析（均值、极值、分数段人数和比例）
5. CSV 文件持久化读取与保存
6. Docker 容器化构建与测试

## 功能清单
1. 初始化加载：程序启动自动尝试从 `student.txt` 加载数据，文件不存在时以空链表启动。
2. 添加记录：尾插法插入新节点，主键为 `学号 + 课程`，重复主键会拒绝。
3. 删除记录：按学号筛选记录后，用户选择课程记录进行删除。
4. 修改成绩：按学号筛选记录后，用户选择课程记录进行成绩修改。
5. 查询记录：支持按学号查询和按姓名查询。
6. 显示全部：表格化输出当前链表中的全部记录。
7. 排序处理：支持插入排序与快速排序。
8. 统计分析：输出平均分、最高分、最低分和各分段占比。
9. 数据保存：支持手动保存；退出时若有未保存数据会提示。

## 数据结构设计
节点结构如下：

```c
typedef struct {
    char student_id[21];
    char name[51];
    char course[51];
    double score;
} StudentRecord;

typedef struct DNode {
    StudentRecord data;
    struct DNode *prev;
    struct DNode *next;
} DNode;

typedef struct {
    DNode *head;
    DNode *tail;
    size_t size;
    int dirty;
} DList;
```

约束规则：

1. `student_id` 必须是 1~20 位数字串。
2. `name/course` 非空且长度不超过 50。
3. `score` 范围为 `[0,100]`。
4. `student_id + course` 作为唯一键。

## 排序算法与复杂度
### 按学号升序（直接插入排序）
1. 最好时间复杂度：`O(n)`
2. 平均/最坏时间复杂度：`O(n^2)`
3. 空间复杂度：`O(1)`

### 按成绩降序（快速排序）
1. 平均时间复杂度：`O(n log n)`
2. 最坏时间复杂度：`O(n^2)`
3. 平均空间复杂度：`O(log n)`（递归栈）
4. 最坏空间复杂度：`O(n)`（递归栈）

## 文件格式说明
默认文件：`student.txt`（UTF-8 CSV）

```csv
student_id,name,course,score
2023001,张三,DataStructure,88.5
```

读取策略：

1. 首行表头可选识别。
2. 非法行会跳过并计入失败统计。
3. 合法记录加载到双向链表中。

保存策略：

1. 先写入临时文件 `*.tmp`。
2. 写入成功后执行 `rename` 原子替换。

## 项目结构
- `/Users/henry.jack/codestaff/prompt2repo/2177/include/list.h`
- `/Users/henry.jack/codestaff/prompt2repo/2177/include/storage.h`
- `/Users/henry.jack/codestaff/prompt2repo/2177/include/sort.h`
- `/Users/henry.jack/codestaff/prompt2repo/2177/include/stats.h`
- `/Users/henry.jack/codestaff/prompt2repo/2177/include/ui.h`
- `/Users/henry.jack/codestaff/prompt2repo/2177/src/list.c`
- `/Users/henry.jack/codestaff/prompt2repo/2177/src/storage.c`
- `/Users/henry.jack/codestaff/prompt2repo/2177/src/sort.c`
- `/Users/henry.jack/codestaff/prompt2repo/2177/src/stats.c`
- `/Users/henry.jack/codestaff/prompt2repo/2177/src/ui.c`
- `/Users/henry.jack/codestaff/prompt2repo/2177/src/main.c`
- `/Users/henry.jack/codestaff/prompt2repo/2177/tests/test_main.c`
- `/Users/henry.jack/codestaff/prompt2repo/2177/student.txt`
- `/Users/henry.jack/codestaff/prompt2repo/2177/Makefile`
- `/Users/henry.jack/codestaff/prompt2repo/2177/Dockerfile`

## 🚀 快速启动
### 本地环境
```bash
cd /Users/henry.jack/codestaff/prompt2repo/2177
make all
make run
```

### 运行测试
```bash
cd /Users/henry.jack/codestaff/prompt2repo/2177
make test
```

### Docker 构建与测试
```bash
cd /Users/henry.jack/codestaff/prompt2repo/2177
docker build -t student-mgmt:latest .
docker run --rm student-mgmt:latest
```

### Docker 交互运行
```bash
docker run --rm -it \
  -v "$(pwd)/student.txt:/app/student.txt" \
  student-mgmt:latest ./student_mgmt
```

## 菜单说明
1. 加载数据
2. 添加记录
3. 删除记录（按学号后选课程）
4. 修改成绩（按学号后选课程）
5. 查询记录（按学号）
6. 查询记录（按姓名）
7. 显示全部记录
8. 按学号排序（直接插入）
9. 按成绩排序（快速排序，降序）
10. 统计分析
11. 保存数据
12. 排序性能测试
0. 退出（若有未保存数据会提示）

## 工程质量说明
1. 编译选项使用 `-std=c11 -Wall -Wextra -Werror`，确保警告即错误。
2. 输入统一采用 `fgets` + `strtol/strtod`，避免 `scanf` 残留问题。
3. 对文件、内存、输入数据均进行错误处理。
4. 单元测试覆盖核心逻辑与边界场景。

## 许可证
当前仓库未附加额外许可证文件，默认按仓库使用约定执行。
