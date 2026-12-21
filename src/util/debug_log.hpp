#ifndef debug_log_hpp
#define debug_log_hpp

#ifdef DEBUG
    #include <iostream>
    #define DEBUG_MSG(msg) \
        do { \
            std::cerr << msg << '\n'; \
        } while (0)
#else
    #define DEBUG_MSG(msg) ((void)0)
#endif

#endif