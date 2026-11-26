// Never defined: a call the archive leaves for the profiler to answer.
void TracyFixtureMark();

int vkmCarelessHalf(int even) {
    TracyFixtureMark();
    return even / 2;
}
