# Coding Standards

## 📋 Project Structure Philosophy

**CRITICAL RULE: Each function/feature must be in its own separate file!**

### File Organization Pattern

```
src/
├── module_name/
│   ├── ModuleName.h              (Main header - declarations only)
│   ├── moduleFeature1.cpp/.h     (Feature 1 implementation)
│   ├── moduleFeature2.cpp/.h     (Feature 2 implementation)
│   └── moduleFeature3.cpp/.h     (Feature 3 implementation)
```

### Rules:

1. **One Responsibility Per File**
   - Each `.cpp` file should contain ONE logical feature/function group
   - Keep files small (< 100 lines ideally)
   - If a file grows too large, split it further

2. **Folder Structure**
   - Every module gets its own folder under `src/`
   - Folder name matches module purpose (lowercase)
   - Main header uses PascalCase for class name

3. **Naming Conventions**
   - Folders: `lowercase` (e.g., `events/`, `config/`, `bluetooth/`)
   - Main headers: `PascalCase.h` (e.g., `ConfigManager.h`, `BleManager.h`)
   - Feature files: `camelCase.cpp/.h` (e.g., `eventsInit.cpp`, `configString.cpp`)
   - Initialization files: `moduleInit.cpp/.h`

4. **Header Files**
   - Main header contains ALL declarations
   - Feature headers contain ONLY their specific function declarations
   - Always include guards (`#ifndef`, `#define`, `#endif`)

5. **Dependencies**
   - Each feature file includes its own header first
   - Then includes main module header
   - Then includes other dependencies
   
6. **Paths and constants**
   - All paths need to be relative, so they work between workstations
   - There cannot be used any hardware unique addresses like MAC address etc.

## 🔨 CMakeLists.txt Pattern

Always list ALL `.cpp` files explicitly:

```cmake
idf_component_register(
    SRCS "main.cpp"
         "module1/feature1.cpp"
         "module1/feature2.cpp"
         "module2/feature1.cpp"
         "module2/feature2.cpp"
    INCLUDE_DIRS "." "module1" "module2"
    REQUIRES ...
)
```

## 🔍 Debug System

The project includes a comprehensive debug system with 6 levels (0-5):

- **Level 0**: Production (no debug overhead)
- **Level 1**: Function entry/exit tracing
- **Level 2**: + Parameter logging
- **Level 3**: + Performance profiling
- **Level 4**: + Memory tracking
- **Level 5**: + Call stack visualization

### Usage in Code:

**CRITICAL: Add debug macros to EVERY function!**

```cpp
#include "debug/Debug.h"  // Always include at the top

void myFunction(const char* param) {
    DEBUG_FUNC_ENTER();           // Level 1 - Function entry
    DEBUG_PARAM_STR(param, param); // Level 2 - Log parameters
    DEBUG_PROFILE();              // Level 3 - Performance timing
    DEBUG_MEM_SNAPSHOT("start");  // Level 4 - Memory tracking
    DEBUG_STACK_TRACE();          // Level 5 - Call stack
    
    // Your code here
    
    DEBUG_FUNC_EXIT();            // Level 1 - Function exit
}

esp_err_t myErrorFunction(int value) {
    DEBUG_FUNC_ENTER();
    DEBUG_PARAM_INT(value, value);
    
    if (value < 0) {
        DEBUG_FUNC_EXIT_RC(ESP_ERR_INVALID_ARG);
        return ESP_ERR_INVALID_ARG;
    }
    
    // Your code here
    
    DEBUG_FUNC_EXIT_RC(ESP_OK);
    return ESP_OK;
}
```

**Debug Macro Checklist for Every Function:**
- ✅ Add `#include "debug/Debug.h"` to the .cpp file
- ✅ Add `DEBUG_FUNC_ENTER()` at the start of every function
- ✅ Add `DEBUG_PARAM_*()` for all function parameters (Level 2)
- ✅ Add `DEBUG_FUNC_EXIT()` or `DEBUG_FUNC_EXIT_RC(ret)` before EVERY return statement
- ✅ For functions returning `esp_err_t`, use `DEBUG_FUNC_EXIT_RC(return_value)`
- ✅ For void functions, use `DEBUG_FUNC_EXIT()`

### Build Commands:

```bash
idf.py build                    # Production (DEBUG_LEVEL=0)
idf.py -DDEBUG_LEVEL=3 build    # With profiling
idf.py -DDEBUG_LEVEL=5 build    # Full debug
```

See [DEBUG_GUIDE.md](DEBUG_GUIDE.md) for complete documentation.

---

**This document is for AI assistant reference - follow these rules strictly in all future code generation!**

