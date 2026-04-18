#include "list.h"
#include "ui.h"

int main(void) {
    DList list;

    list_init(&list);
    run_cli(&list, "student.txt");
    list_destroy(&list);

    return 0;
}
