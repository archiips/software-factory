extern "C" __attribute__((visibility("default"), used)) const char *__asan_default_options() {
    return "malloc_context_size=0";
}
