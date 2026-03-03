#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/stat.h>

// Przykladowa zmienna globalna
int licznik = 42;

void run_daemon() {
    // Kod demona, dostęp do zmiennych globalnych (np. licznik)
    FILE *log = fopen("/tmp/daemon.log", "a+");
    if (log) {
        fprintf(log, "Jestem demonem! licznik=%d\n", licznik);
        fclose(log);
    }
    // Tutaj dodaj główną pętlę demona, np. while(1) { ... }
    sleep(5); // Symulacja pracy
}

int main() {
    pid_t pid;

    // Pierwszy fork – odłączenie się od terminala
    pid = fork();
    if (pid < 0) exit(EXIT_FAILURE);
    if (pid > 0) exit(EXIT_SUCCESS); // Rodzic kończy

    // Stanie się liderem sesji i procesu grupy
    if (setsid() < 0) exit(EXIT_FAILURE);

    // Drugi fork – gwarantuje brak terminala sterującego
    pid = fork();
    if (pid < 0) exit(EXIT_FAILURE);
    if (pid > 0) exit(EXIT_SUCCESS); // Proces dziecka kończy

    // Ustawienie uprawnień plików
    umask(0);

    // Zmiana katalogu roboczego na root
    chdir("/");

    // Zamknięcie deskryptorów stdin/out/err, opcjonalnie
    // fclose(stdin); fclose(stdout); fclose(stderr);

    // Zmienna licznik jest nadal widoczna i możemy jej użyć:
    licznik += 10;

    run_daemon();

    exit(EXIT_SUCCESS);
}
