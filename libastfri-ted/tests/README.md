# Build
To build tests build the target `astfri-ted-tests`.
Tests in `CppSourceTedTest.cpp` use the C++ frontend, so they are built only
with `-DASTFRI_BUILD_IN_CPP=ON`.

# Run
To run tests from `build`:
```sh
./out/bin/astfri-ted-tests
```
See [Catch2 doc](https://catch2-temp.readthedocs.io/en/latest/command-line.html)
for command line arguments.
