


namespace fun_gate {
    

// foward declaration of FunGateRegister__ functions
#define X(FUNC_NAME) extern void FUNC_NAME ();
#include <generated_register_func_list.inc>
#undef X



void ContentPlugin_RegisterAll () {
    
    // call FunGateRegister__ functions
#define X(FUNC_NAME) FUNC_NAME();
    #include <generated_register_func_list.inc>
#undef X

}


} // namespace fun_gate