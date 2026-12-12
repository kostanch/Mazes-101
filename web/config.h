#define l_signalT int
#define l_randomizePivot() (~0u)
/* No longjmp in this WASI toolchain. Only the two bundled chunks are run.
   An unexpected script error traps and is handled by the browser host. */
#define LUAI_THROW(L,c) __builtin_trap()
#define LUAI_TRY(L,c,a) do { a } while (0)
#define luai_jmpbuf int
