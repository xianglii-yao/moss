/*
loops syntax:
    for loop can be implemented as follows:
    for declaration, comparision, incremant { body };

    while loop:
    while condition { body };

    if/else statements:
    if condition { body };

*/
fn main():int {
    arr = [1,2,3,4,5];

    for int i = 0; i < 5; i++ {
        arr[i] = arr[1] * 2;
    }

    return 0;
}
