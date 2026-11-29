#include <stdio.h>

#define MAX_PROCESS 50
#define MAX_BLOCKS 500
#define BLOCKS_PER_LINE 6

/*
 * Yazan: Uye 1
 * Aciklama: Algoritma calismadan once hesaplanan ve gecici dizileri sifirlar;
 * static lokal degisken ile toplam sifirlama cagrisini takip eder.
 */
void reset_simulation_state(
    int n,
    const int burst[],
    int finish[],
    int turnaround[],
    int waiting[],
    int remaining[],
    int block_type[],
    int block_pid[],
    int block_start[],
    int block_end[],
    int *block_count,
    int *context_switches
) {
    static int total_resets = 0;
    int i;

    total_resets++;
    *block_count = 0;
    *context_switches = 0;

    for (i = 0; i < n; i++) {
        finish[i] = 0;
        turnaround[i] = 0;
        waiting[i] = 0;
        remaining[i] = burst[i];
    }

    for (i = 0; i < MAX_BLOCKS; i++) {
        block_type[i] = 0;
        block_pid[i] = 0;
        block_start[i] = 0;
        block_end[i] = 0;
    }
}

/*
 * Yazan: Uye 1
 * Aciklama: Gantt semasina yeni bir blok (0: BOS, 1: SUREC) ekler ve
 * kurallara gore baglam degisimi (context switch) sayacini gunceller.
 */
void append_gantt_block(
    int type,
    int pid_val,
    int start_t,
    int end_t,
    int block_type[],
    int block_pid[],
    int block_start[],
    int block_end[],
    int *block_count,
    int *last_process_pid,
    int *has_prev_process,
    int *context_switches
) {
    int idx = *block_count;

    if (end_t <= start_t || idx >= MAX_BLOCKS) {
        return;
    }

    block_type[idx] = type;
    block_pid[idx] = pid_val;
    block_start[idx] = start_t;
    block_end[idx] = end_t;
    *block_count = idx + 1;

    /* Ilk surec ve BOS bloklari sayilmaz; ayni surec art arda calisirsa artmaz */
    if (type == 1) {
        if (*has_prev_process == 1 && *last_process_pid != pid_val) {
            (*context_switches)++;
        }
        *last_process_pid = pid_val;
        *has_prev_process = 1;
    }
}

/*
 * Yazan: Uye 1
 * Aciklama: Tum surecler tamamlandiysa 1, bitmemis surec varsa 0 dondurur.
 */
int all_finished(int n, const int remaining[]) {
    int i;
    for (i = 0; i < n; i++) {
        if (remaining[i] > 0) {
            return 0;
        }
    }
    return 1;
}

/*
 * Yazan: Uye 1
 * Aciklama: Hicbir surec gelmemisse (remaining > 0 ve arrival > current_time)
 * bitmemis sureclerin en erken gelis zamanini bulur.
 */
int earliest_arriving_unfinished(int n, const int arrival[], const int remaining[]) {
    int i;
    int earliest = -1;

    for (i = 0; i < n; i++) {
        if (remaining[i] > 0) {
            if (earliest == -1 || arrival[i] < earliest) {
                earliest = arrival[i];
            }
        }
    }
    return earliest;
}

/*
 * Yazan: Uye 1
 * Aciklama: Donus ve bekleme surelerini hesaplar; ortalama bekleme ve ortalama
 * donus surelerini pointer parametrelerle dondurur.
 */
void compute_metrics(
    int n,
    const int arrival[],
    const int burst[],
    const int finish[],
    int turnaround[],
    int waiting[],
    double *avg_waiting,
    double *avg_turnaround
) {
    int i;
    double sum_wt = 0.0;
    double sum_tat = 0.0;

    for (i = 0; i < n; i++) {
        turnaround[i] = finish[i] - arrival[i];
        waiting[i] = turnaround[i] - burst[i];
        sum_wt += (double)waiting[i];
        sum_tat += (double)turnaround[i];
    }

    if (n > 0) {
        *avg_waiting = sum_wt / (double)n;
        *avg_turnaround = sum_tat / (double)n;
    } else {
        *avg_waiting = 0.0;
        *avg_turnaround = 0.0;
    }
}

/*
 * Yazan: Uye 1
 * Aciklama: Algoritma adini, Gantt semasini (her satirda en fazla 6 blok),
 * surec sonuclarini ve ozet metrikleri ekrana yazdirir.
 */
void print_algorithm_report(
    const char algo_name[],
    int n,
    const int pid[],
    const int arrival[],
    const int burst[],
    const int finish[],
    const int turnaround[],
    const int waiting[],
    const int block_type[],
    const int block_pid[],
    const int block_start[],
    const int block_end[],
    int block_count,
    int context_switches,
    double avg_waiting,
    double avg_turnaround
) {
    int i;

    printf("\n========================================\n");
    printf("ALGORITMA: %s\n", algo_name);
    printf("========================================\n");

    printf("Gantt Semasi:\n");
    for (i = 0; i < block_count; i++) {
        if (block_type[i] == 0) {
            printf("[BOS %d-%d]", block_start[i], block_end[i]);
        } else {
            printf("[P%d %d-%d]", block_pid[i], block_start[i], block_end[i]);
        }

        if ((i + 1) % BLOCKS_PER_LINE == 0 || i == block_count - 1) {
            printf("\n");
        } else {
            printf(" ");
        }
    }

    printf("\nSonuc Tablosu:\n");
    printf("Surec\tGelis\tCPU\tBitis\tDonus\tBekleme\n");
    for (i = 0; i < n; i++) {
        printf("P%d\t%d\t%d\t%d\t%d\t%d\n",
               pid[i], arrival[i], burst[i], finish[i], turnaround[i], waiting[i]);
    }

    printf("\nOzet:\n");
    printf("Ortalama Bekleme Suresi: %.2f\n", avg_waiting);
    printf("Ortalama Donus Suresi : %.2f\n", avg_turnaround);
    printf("Baglam Degisimi       : %d\n", context_switches);
}

/*
 * Yazan: Uye 1
 * Aciklama: FCFS (First Come First Served) algoritmasini calistirir.
 * Gelis zamani erken olan, esitse numarasi kucuk olan once calisir.
 */
void run_fcfs(
    int n,
    const int pid[],
    const int arrival[],
    const int burst[],
    int finish[],
    int turnaround[],
    int waiting[],
    int remaining[],
    int block_type[],
    int block_pid[],
    int block_start[],
    int block_end[],
    int *block_count,
    int *context_switches,
    double *avg_waiting,
    double *avg_turnaround
) {
    int current_time = 0;
    int last_pid = -1;
    int has_prev = 0;

    reset_simulation_state(
        n, burst, finish, turnaround, waiting, remaining,
        block_type, block_pid, block_start, block_end, block_count, context_switches
    );

    while (!all_finished(n, remaining)) {
        int i;
        int chosen = -1;

        for (i = 0; i < n; i++) {
            if (remaining[i] > 0) {
                if (chosen == -1 ||
                    arrival[i] < arrival[chosen] ||
                    (arrival[i] == arrival[chosen] && pid[i] < pid[chosen])) {
                    chosen = i;
                }
            }
        }

        if (chosen == -1) {
            break;
        }

        if (current_time < arrival[chosen]) {
            append_gantt_block(
                0, 0, current_time, arrival[chosen],
                block_type, block_pid, block_start, block_end, block_count,
                &last_pid, &has_prev, context_switches
            );
            current_time = arrival[chosen];
        }

        append_gantt_block(
            1, pid[chosen], current_time, current_time + burst[chosen],
            block_type, block_pid, block_start, block_end, block_count,
            &last_pid, &has_prev, context_switches
        );

        current_time += burst[chosen];
        remaining[chosen] = 0;
        finish[chosen] = current_time;
    }

    compute_metrics(n, arrival, burst, finish, turnaround, waiting, avg_waiting, avg_turnaround);
    print_algorithm_report(
        "FCFS", n, pid, arrival, burst, finish, turnaround, waiting,
        block_type, block_pid, block_start, block_end, *block_count,
        *context_switches, *avg_waiting, *avg_turnaround
    );
}

/*
 * Yazan: Uye 2
 * Aciklama: Kesintisiz SJF (Shortest Job First) algoritmasini calistirir.
 * Gelmis ve bitmemis sureclerden CPU suresi en kisa olani secer;
 * esitlikte gelis zamani, o da esitse surec numarasi kucuk olan secilir.
 */
void run_sjf(
    int n,
    const int pid[],
    const int arrival[],
    const int burst[],
    int finish[],
    int turnaround[],
    int waiting[],
    int remaining[],
    int block_type[],
    int block_pid[],
    int block_start[],
    int block_end[],
    int *block_count,
    int *context_switches,
    double *avg_waiting,
    double *avg_turnaround
) {
    int current_time = 0;
    int last_pid = -1;
    int has_prev = 0;

    reset_simulation_state(
        n, burst, finish, turnaround, waiting, remaining,
        block_type, block_pid, block_start, block_end, block_count, context_switches
    );

    while (!all_finished(n, remaining)) {
        int i;
        int chosen = -1;

        for (i = 0; i < n; i++) {
            if (remaining[i] > 0 && arrival[i] <= current_time) {
                if (chosen == -1 ||
                    burst[i] < burst[chosen] ||
                    (burst[i] == burst[chosen] && arrival[i] < arrival[chosen]) ||
                    (burst[i] == burst[chosen] && arrival[i] == arrival[chosen] && pid[i] < pid[chosen])) {
                    chosen = i;
                }
            }
        }

        if (chosen == -1) {
            int next_arrival = earliest_arriving_unfinished(n, arrival, remaining);
            if (next_arrival > current_time) {
                append_gantt_block(
                    0, 0, current_time, next_arrival,
                    block_type, block_pid, block_start, block_end, block_count,
                    &last_pid, &has_prev, context_switches
                );
                current_time = next_arrival;
            }
        } else {
            append_gantt_block(
                1, pid[chosen], current_time, current_time + burst[chosen],
                block_type, block_pid, block_start, block_end, block_count,
                &last_pid, &has_prev, context_switches
            );
            current_time += burst[chosen];
            remaining[chosen] = 0;
            finish[chosen] = current_time;
        }
    }

    compute_metrics(n, arrival, burst, finish, turnaround, waiting, avg_waiting, avg_turnaround);
    print_algorithm_report(
        "SJF", n, pid, arrival, burst, finish, turnaround, waiting,
        block_type, block_pid, block_start, block_end, *block_count,
        *context_switches, *avg_waiting, *avg_turnaround
    );
}

/*
 * Yazan: Uye 3
 * Aciklama: Round Robin algoritmasini (P1..Pn dairesel tur) calistirir.
 * Bir turda hicbir surec calismazsa BOS kurali uygulanir.
 */
void run_round_robin(
    int n,
    int quantum,
    const int pid[],
    const int arrival[],
    const int burst[],
    int finish[],
    int turnaround[],
    int waiting[],
    int remaining[],
    int block_type[],
    int block_pid[],
    int block_start[],
    int block_end[],
    int *block_count,
    int *context_switches,
    double *avg_waiting,
    double *avg_turnaround
) {
    int current_time = 0;
    int last_pid = -1;
    int has_prev = 0;

    reset_simulation_state(
        n, burst, finish, turnaround, waiting, remaining,
        block_type, block_pid, block_start, block_end, block_count, context_switches
    );

    while (!all_finished(n, remaining)) {
        int i;
        int ran_in_tour = 0;

        for (i = 0; i < n; i++) {
            if (remaining[i] > 0 && arrival[i] <= current_time) {
                int exec_time = (remaining[i] < quantum) ? remaining[i] : quantum;

                append_gantt_block(
                    1, pid[i], current_time, current_time + exec_time,
                    block_type, block_pid, block_start, block_end, block_count,
                    &last_pid, &has_prev, context_switches
                );

                current_time += exec_time;
                remaining[i] -= exec_time;
                ran_in_tour = 1;

                if (remaining[i] == 0) {
                    finish[i] = current_time;
                }
            }
        }

        if (!ran_in_tour && !all_finished(n, remaining)) {
            int next_arrival = earliest_arriving_unfinished(n, arrival, remaining);
            if (next_arrival > current_time) {
                append_gantt_block(
                    0, 0, current_time, next_arrival,
                    block_type, block_pid, block_start, block_end, block_count,
                    &last_pid, &has_prev, context_switches
                );
                current_time = next_arrival;
            }
        }
    }

    compute_metrics(n, arrival, burst, finish, turnaround, waiting, avg_waiting, avg_turnaround);
    print_algorithm_report(
        "Round Robin", n, pid, arrival, burst, finish, turnaround, waiting,
        block_type, block_pid, block_start, block_end, *block_count,
        *context_switches, *avg_waiting, *avg_turnaround
    );
}

/*
 * Yazan: Tum Grup Uyeleri
 * Aciklama: Uc algoritmanin ortalama bekleme surelerini yan yana yazdirir ve
 * esitlikte FCFS -> SJF -> Round Robin onceligiyle en dusuk olani secer.
 */
void print_comparison(double fcfs_wt, double sjf_wt, double rr_wt) {
    const char *best_name = "FCFS";
    double best_wt = fcfs_wt;

    /* Kucuk ondalik sapmalari icin 1e-9 tolerans */
    if (sjf_wt < best_wt - 1e-9) {
        best_wt = sjf_wt;
        best_name = "SJF";
    }
    if (rr_wt < best_wt - 1e-9) {
        best_wt = rr_wt;
        best_name = "Round Robin";
    }

    printf("\n========================================\n");
    printf("KARSILASTIRMA (Ortalama Bekleme Suresi)\n");
    printf("========================================\n");
    printf("FCFS: %.2f | SJF: %.2f | Round Robin: %.2f\n", fcfs_wt, sjf_wt, rr_wt);
    printf("En dusuk ortalama bekleme suresi: %s (%.2f)\n", best_name, best_wt);
}

/*
 * Yazan: Tum Grup Uyeleri
 * Aciklama: Girdiyi okur, FCFS, SJF ve Round Robin simülasyonlarini sirayla
 * calistirir ve karsilastirma sonucunu yazdirir.
 */
int main(void) {
    int n;
    int quantum;
    int i;

    int pid[MAX_PROCESS];
    int arrival[MAX_PROCESS];
    int burst[MAX_PROCESS];
    int finish[MAX_PROCESS];
    int turnaround[MAX_PROCESS];
    int waiting[MAX_PROCESS];
    int remaining[MAX_PROCESS];

    int block_type[MAX_BLOCKS];
    int block_pid[MAX_BLOCKS];
    int block_start[MAX_BLOCKS];
    int block_end[MAX_BLOCKS];
    int block_count = 0;
    int context_switches = 0;

    double fcfs_wt = 0.0, fcfs_tat = 0.0;
    double sjf_wt = 0.0, sjf_tat = 0.0;
    double rr_wt = 0.0, rr_tat = 0.0;

    printf("Surec sayisini girin (1-%d): ", MAX_PROCESS);
    if (scanf("%d", &n) != 1 || n <= 0 || n > MAX_PROCESS) {
        printf("Gecersiz surec sayisi.\n");
        return 1;
    }

    for (i = 0; i < n; i++) {
        pid[i] = i + 1;
        printf("P%d gelis zamani ve CPU suresi: ", pid[i]);
        if (scanf("%d %d", &arrival[i], &burst[i]) != 2 || arrival[i] < 0 || burst[i] <= 0) {
            printf("Gecersiz surec degeri.\n");
            return 1;
        }
    }

    printf("Round Robin zaman dilimi (quantum): ");
    if (scanf("%d", &quantum) != 1 || quantum <= 0) {
        printf("Gecersiz quantum degeri.\n");
        return 1;
    }

    run_fcfs(
        n, pid, arrival, burst, finish, turnaround, waiting, remaining,
        block_type, block_pid, block_start, block_end, &block_count,
        &context_switches, &fcfs_wt, &fcfs_tat
    );

    run_sjf(
        n, pid, arrival, burst, finish, turnaround, waiting, remaining,
        block_type, block_pid, block_start, block_end, &block_count,
        &context_switches, &sjf_wt, &sjf_tat
    );

    run_round_robin(
        n, quantum, pid, arrival, burst, finish, turnaround, waiting, remaining,
        block_type, block_pid, block_start, block_end, &block_count,
        &context_switches, &rr_wt, &rr_tat
    );

    print_comparison(fcfs_wt, sjf_wt, rr_wt);

    return 0;
}