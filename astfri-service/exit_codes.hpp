#ifndef ASTFRI_SERVICE_EXIT_CODES_HPP
#define ASTFRI_SERVICE_EXIT_CODES_HPP

// exit code meanings:
//  - 0 - OK
//  - 1X - problem with astfri wrapper
//  - 2X - problem with input library
//  - 3X - problem with output library
#define EXIT_OK 0
#define EXIT_ASTFRI_WRAPPER_ERROR 10
#define EXIT_INPUT_LIB_ERROR 20
#define EXIT_OUTPUT_LIB_ERROR 30

#endif
