# Web Server Makefile for Windows (MinGW)
# ================================可视化执行流程=======================================	
# 执行 make 时：
#1. 需要构建 webserver.exe（目标）
#2. webserver.exe 需要 main.o web_server_win.o thread_pool.o
#3. 对于每个 .o 文件，匹配模式规则 %.o: %.c

# 编译 main.c:
#匹配规则：main.o: main.c web_server_win.h thread_pool.h
#执行命令：gcc -Wall -O2 -I. -c main.c -o main.o
#           ↑             ↑       ↑        ↑
#           CC          CFLAGS    $<       $@
# 编译 web_server_win.c:
# ......
# 编译 thread_pool.c:
# ......

# 最后链接：
#执行规则：webserver.exe: main.o web_server_win.o thread_pool.o
#执行命令：gcc -Wall -O2 -I. -o webserver.exe main.o web_server_win.o thread_pool.o -lws2_32
#           ↑             ↑         ↑                           ↑
#           CC          CFLAGS      $@                       OBJECTS
# ============================（makefile三要素：目标、依赖、命令）==========================

# 一：变量定义
#	（1）编译器相关变量
# 	CC，指定编译器为 gcc（GNU C Compiler）
# 	CFLAGS，编译选项：-Wall：显示所有警告； -O2：优化级别2（平衡优化）； -I.：在当前目录查找头文件
# 	LDFLAGS，链接选项：链接Windows Socket库
# 	TARGET，最终生成的可执行文件名
CC      = gcc
CFLAGS  = -O2 -I.
LDFLAGS = -pthread
TARGET  = webserver.exe

#	（2）源文件变量
# 	SOURCES，列出所有C源文件
# 	HEADERS，列出所有头文件
# 	OBJECTS，对象文件列表，将SOURCES中的.c替换为.o
#	addprefix 将 obj/ 前缀添加到所有目标文件
# 	从 .o 文件派生 .d 文件
SOURCES = main.c web_server_win.c thread_pool.c
#HEADERS = web_server_win.h thread_pool.h
SRC_DIR = .
OBJ_DIR = obj
OBJECTS = $(addprefix $(OBJ_DIR)/, $(SOURCES:.c=.o))


#	注：
# 		特殊变量（配置构建环境）：   CC、CXX、CFLAGS、CXXFLAGS、AR、RM ； CURDIR、VPATH ； MAKE、MAKEFLAGS、MAKECMDGOALS ； 
# 		自动变量（简化规则命令） ：	$@：目标文件名  $<：第一个依赖项  $^：所有依赖项（去重）  $+：所有依赖项（不去重）	  $?：比目标新的依赖项  $*：去掉后缀的文件名   

# 二：构建规则
# 	（1）默认目标，默认目标名为all，依赖$(TARGET)，执行make时默认会构建all目标
all: $(TARGET)

$(OBJ_DIR):
	@if not exist $(OBJ_DIR) mkdir $(OBJ_DIR)

# 	（2）链接规则
# 	目标：webserver.exe，依赖所有.o文件
# 	@表示不显示命令本身
# 	$(CC)... 执行链接，$@ 表示目标文件（webserver.exe）
# 	显示完成信息
$(TARGET): $(OBJECTS)
	@echo Linking $(TARGET)...
	$(CC) $(CFLAGS) -o $@ $(OBJECTS) $(LDFLAGS)
	@echo Build complete.

# 	（3）编译规则
# 	模式规则：从.c生成.o ，% 是通配符，匹配任何字符串，依赖：对应的.c文件和所有头文件， $(HEADERS)当头文件改变时重新编译，| $(OBJ_DIR)确保目录先被创建
# 	$< 表示第一个依赖项（.c文件）
# 	$(CC)... ，执行编译，-c：只编译不链接，所以$@（目标文件）是.o （自动变量的值取决于当前正在执行的规则）
$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c $(HEADERS) | $(OBJ_DIR)
	@echo Compiling $<...
	$(CC) $(CFLAGS) -c $< -o $@


# 三：辅助目标
# 	（1）清理规则
# 	clean， 清理目标，没有依赖
# 	if ... del $(TARGET)， 如果存在可执行文件则删除
# 	if ... rmdir obj, 删除obj目录，/Q：安静模式，不提示确认，/S：递归删除子目录， 2>nul：隐藏错误信息
# 	if ... del *.o, 删除所有.o文件
# 	if ...del *.d, 删除依赖文件
clean:
	@echo Cleaning up...
	@if exist $(TARGET) del $(TARGET)
	@if exist $(OBJ_DIR) rmdir /S /Q $(OBJ_DIR) 2>nul
	@if exist *.o del *.o
	@if exist *.d del *.d
	@echo Clean complete.

# 	（2）运行规则
# 	依赖$(TARGET)，确保先编译
# 	运行程序并传递参数8080
run: $(TARGET)
	@echo Starting server on port 8080...
	$(TARGET) 8080

# 	（3）调试构建规则
# 	重写CFLAGS，添加调试选项， +=：追加，不覆盖原有选项， -g：生成调试信息， -DDEBUG：定义DEBUG宏
# 	debug目标有两个依赖，先执行clean，再执行all
debug: CFLAGS += -g -DDEBUG
debug: clean all

# 	（4）发行构建规则
# 	添加发布选项， -O3：最高优化级别， -DNDEBUG：关闭断言
# 	先清理再构建
release: CFLAGS += -O3 -DNDEBUG
release: clean all



# 四：高级功能
# 	（1）依赖文件生成（可选）
# 	%.d: %.c， 从.c生成.d（依赖文件）
# 	-MM：生成不包含系统头文件的依赖规则， > $@：输出重定向到目标文件
# 	-include $(SOURCES:.c=.d)， 包含所有.d文件， -：忽略错误（文件不存在时）， include：包含其他Makefile
#%.d: %.c
#	@$(CC) -MM $< > $@

#-include $(SOURCES:.c=.d)

# 	（2）伪目标声明
# 	声明all clean run debug releas这些是伪目标， 伪目标不代表实际文件， 防止与同名文件冲突
.PHONY: all clean run debug release