int main() {
  int value = 0;
label:
  ++value;
  if (value < 2) goto label;
  return value;
}
