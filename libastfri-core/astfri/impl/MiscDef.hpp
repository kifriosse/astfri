#ifndef ASTFRI_IMPL_MISC_DEF_HPP
#define ASTFRI_IMPL_MISC_DEF_HPP

#include <string>


namespace astfri {


struct Symbol : ASTNode {
    std::string name;
};
ASTFRI_REGISTER_TYPE(Symbol);
ASTFRI_ADD_NODE_CONSTRUCTOR(Symbol);


} // namespace astfri

#endif
