# libws 测试

Catch2 + CTest。默认只跑 `[core]`（无本机 MySQL / 无长跑 Timer）。

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build
ctest --test-dir build --output-on-failure
# 等价：./build/bin/libws_tests "[core]"
```

可选：

```bash
./build/bin/libws_tests "[net]"
LIBWS_RUN_TIMER_TEST=1 ./build/bin/libws_tests "[timer]"
LIBWS_RUN_DB_TEST=1 LIBWS_MYSQL_DATABASE=testdb ./build/bin/libws_tests "[db]"
```

`test/src/Test*.cpp` 仍为旧 `bool test*()`；`src/main.cpp` 用 `TEST_CASE` 薄包装。新断言优先写到 `test/unit/`。
