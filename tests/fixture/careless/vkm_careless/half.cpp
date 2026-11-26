/// Stands in for a function of the profiler. It is never defined, so the call of it stays an undefined symbol.
void TracyFixtureMark();

int vkmCarelessHalf(int even) {
    TracyFixtureMark();
    return even / 2;
}
