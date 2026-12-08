# libws 测试

Catch2 + CTest。默认只跑 `[core]`（无本机 MySQL / 无长跑 Timer）。

P0 真断言在 `test/unit/`（ByteArray / RingBuffer / String / Event）。其余演示向用例标 `[demo]`，不进默认闸门；DB / Net / Timer 仍为可选标签。

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build
ctest --test-dir build --output-on-failure
# 等价：./build/bin/libws_tests "[core]"
```

可选：

```bash
./build/bin/libws_tests "[demo]"
./build/bin/libws_tests "[net]"
LIBWS_RUN_TIMER_TEST=1 ./build/bin/libws_tests "[timer]"
LIBWS_RUN_DB_TEST=1 LIBWS_MYSQL_DATABASE=testdb ./build/bin/libws_tests "[db]"
```
