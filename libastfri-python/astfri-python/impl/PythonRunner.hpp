#ifndef ASTFRI_PYTHON_PYTHONRUNNER_HPP
#define ASTFRI_PYTHON_PYTHONRUNNER_HPP

#include <astfri-python/Config.hpp>

#include <string>
#include <vector>

namespace astfri::python {

std::string run_parser(const Config& config, const std::vector<std::string>& args);

} // namespace astfri::python

#endif
