# drogon 编译 debian12 

- 编译机

  不启用 libbrotli-dev libc-ares-dev

  ```shell
  apt install build-essential cmake valgrind
  apt install  libjsoncpp-dev libyaml-cpp-dev uuid-dev libssl-dev libpq-dev libmariadb-dev  libhiredis-dev libsqlite3-dev
  cmake -DBUILD_BROTLI=OFF -  -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=install ..
  ```

- 生产环境

  pg、mysql、sqlite、redis 支持

  ```shell
  apt install  libjsoncpp-dev libyaml-cpp-dev uuid-dev libssl-dev libpq-dev libmariadb-dev  libhiredis-dev libsqlite3-dev libc-ares-dev
  ```
  
- manjaro

  ```shell
  jsoncpp yaml-cpp util-linux-libs postgresql-libs mariadb-clients  sqlite hiredis
  ```

  

# web 编译

正常编译，在编译机上编译完成后，可以进行一次内存检查

```shell
valgrind --tool=memcheck  \
    --leak-check=full  \
    --show-leak-kinds=all  \
    --undef-value-errors=no  \
    --log-file=log \
    ./cpp-onvif-web
```

之后检查 log 文件，目前看只有几百字节的泄露，属于微不足道的范畴



```shell
==7748== LEAK SUMMARY:
==7748==    definitely lost: 165 bytes in 2 blocks
==7748==    indirectly lost: 216 bytes in 7 blocks
==7748==      possibly lost: 0 bytes in 0 blocks
==7748==    still reachable: 0 bytes in 0 blocks
==7748==         suppressed: 0 bytes in 0 blocks
==7748== 
==7748== For lists of detected and suppressed errors, rerun with: -s
==7748== ERROR SUMMARY: 103 errors from 89 contexts (suppressed: 0 from 0)


==7772== LEAK SUMMARY:
==7772==    definitely lost: 0 bytes in 0 blocks
==7772==    indirectly lost: 0 bytes in 0 blocks
==7772==      possibly lost: 368 bytes in 1 blocks
==7772==    still reachable: 16 bytes in 1 blocks
==7772==         suppressed: 0 bytes in 0 blocks
==7772== 
==7772== For lists of detected and suppressed errors, rerun with: -s
==7772== ERROR SUMMARY: 1 errors from 1 contexts (suppressed: 0 from 0)
```

