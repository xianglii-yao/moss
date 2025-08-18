fn main(): int {
    // Single type array (inferred)
    msg = ["hello", "world"];

    // Mixed type array (explicit)
    arr {int, string} = ["hello", 5, "guys"];

    // Access elements
    int num = arr[1];

    if num == 5 {
        arr[1] = 0;
    }

    return 0;
}
