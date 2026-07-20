# Issues

## #1 CMake Policy Warning

**Issue**

`CMake Warning (policy) at CMakeLists.txt:8 (find_package):Policy CMP0074 is not set: find_package uses <PackageName>_ROOT variables.`

**Solution**

Added line `cmake_policy(SET CMP0074 NEW)` at the beginning of `CMakeLists.txt` .

## #2 Dangerous `clean.bat`

**Issue**

`clean.bat` cleans everything.

**Solution**

Added line `cd build` at the beginning of `clean.bat` .

## #3 Hardcoded IP

**Issue**

client IP is hardcoded.

**Solution**

Added a settings.json. 

## #4 Missing Includes in `utf_cvt.hpp`

**Issue**

Missing Includes in `utf_cvt.hpp` for `std` libs.

**Solution**

Added

```cpp
#include <string>
#include <cstddef>
```

at the beginning of `utf_cvt.hpp` .

## #5 Bad way dealing quit button

**Issue**

Quit button caused no destroy.

## #6 Bad `O` command

**Issue**

All collapsed when `O` command sent when not logged in. 

**Solution**

Deleted extra parsing on server side. 
