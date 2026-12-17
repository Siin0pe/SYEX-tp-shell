// Programme de l'exercice 2 (donné par le sujet).
// compilation : gcc -Wall -Wextra -o abcdef abcdef.c

#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>

int main(void) {
    pid_t f1 = fork();                                  /* l. 9  */
    if (f1 == 0) {                                      /* fils1 */
        pid_t pf = fork();                              /* l. 11 */
        if (pf == 0) {                                  /* petit-fils */
            write(1, "D ", 2);                          /* l. 13 */
            exit(0);
        }
        write(1, "B ", 2);                              /* l. 16 */
        waitpid(pf, NULL, 0);                           /* l. 17 */
        write(1, "C ", 2);                              /* l. 18 */
        exit(0);
    }
    write(1, "A ", 2);                                  /* l. 21 */
    pid_t f2 = fork();                                  /* l. 22 */
    if (f2 == 0) {                                      /* fils2 */
        write(1, "E ", 2);                              /* l. 24 */
        exit(0);
    }
    waitpid(f1, NULL, 0);                               /* l. 27 */
    write(1, "F ", 2);                                  /* l. 28 */
    waitpid(f2, NULL, 0);                               /* l. 29 */
    write(1, "\n", 1);                                  /* l. 30 */
    return 0;
}
