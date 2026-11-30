#include <fun_tree/funtree_generated_code_entry.h>

#include <fun_tree/code_set_registry.h>



namespace fun_gate {


extern void FuntreeGeneratedCode_registerCodeChunk_0  ();
extern void FuntreeGeneratedCode_registerCodeChunk_1  ();
extern void FuntreeGeneratedCode_registerCodeChunk_2  ();
extern void FuntreeGeneratedCode_registerCodeChunk_3  ();
extern void FuntreeGeneratedCode_registerCodeChunk_4  ();
extern void FuntreeGeneratedCode_registerCodeChunk_5  ();
extern void FuntreeGeneratedCode_registerCodeChunk_6  ();
extern void FuntreeGeneratedCode_registerCodeChunk_7  ();
extern void FuntreeGeneratedCode_registerCodeChunk_8  ();
extern void FuntreeGeneratedCode_registerCodeChunk_9  ();
extern void FuntreeGeneratedCode_registerCodeChunk_10 ();
extern void FuntreeGeneratedCode_registerCodeChunk_11 ();
extern void FuntreeGeneratedCode_registerCodeChunk_12 ();
extern void FuntreeGeneratedCode_registerCodeChunk_13 ();
extern void FuntreeGeneratedCode_registerCodeChunk_14 ();
extern void FuntreeGeneratedCode_registerCodeChunk_15 ();


extern "C" {

bool FuntreeGeneratedCode_load () {

    fun_tree::CodeSetRegistry::unregisterAllCodeSets();

    FuntreeGeneratedCode_registerCodeChunk_0 ();
    FuntreeGeneratedCode_registerCodeChunk_1 ();
    FuntreeGeneratedCode_registerCodeChunk_2 ();
    FuntreeGeneratedCode_registerCodeChunk_3 ();
    FuntreeGeneratedCode_registerCodeChunk_4 ();
    FuntreeGeneratedCode_registerCodeChunk_5 ();
    FuntreeGeneratedCode_registerCodeChunk_6 ();
    FuntreeGeneratedCode_registerCodeChunk_7 ();
    FuntreeGeneratedCode_registerCodeChunk_8 ();
    FuntreeGeneratedCode_registerCodeChunk_9 ();
    FuntreeGeneratedCode_registerCodeChunk_10();
    FuntreeGeneratedCode_registerCodeChunk_11();
    FuntreeGeneratedCode_registerCodeChunk_12();
    FuntreeGeneratedCode_registerCodeChunk_13();
    FuntreeGeneratedCode_registerCodeChunk_14();
    FuntreeGeneratedCode_registerCodeChunk_15();

    return true;
}


void FuntreeGeneratedCode_unload () {
    fun_tree::CodeSetRegistry::unregisterAllCodeSets();
}

}  // extern "C"



} // namespace fun_gate
