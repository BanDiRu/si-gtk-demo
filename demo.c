/*
 * demo.c — Интерактивная демонстрация тем по языку Си (GTK3, вкладки)
 *
 * Сборка:
 *   gcc $(pkg-config --cflags gtk+-3.0) -Wall -o demo demo.c \
 *       $(pkg-config --libs gtk+-3.0)
 *
 * Запуск:
 *   ./demo
 *   ./demo --imya Ivan --god 2003
 */

#include <gtk/gtk.h>
#include <stdio.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <fcntl.h>
#include <unistd.h>
#include <stdarg.h>
#include <errno.h>

/* ===== argc/argv программы (сохраняем при старте) ===== */
static int    g_argc;
static char **g_argv;

/* ============================================================
 * Общие маленькие помощники для текстовых полей (логов)
 * ============================================================ */

static void buf_clear(GtkTextBuffer *buf) {
    gtk_text_buffer_set_text(buf, "", -1);
}

static void buf_set(GtkTextBuffer *buf, const char *text) {
    gtk_text_buffer_set_text(buf, text, -1);
}

/* добавить строку в конец лога (вариадическая — как printf) */
static void log_add(GtkTextBuffer *buf, const char *fmt, ...) {
    char text[512];
    va_list args;
    va_start(args, fmt);
    vsnprintf(text, sizeof(text), fmt, args);
    va_end(args);

    GtkTextIter iter;
    gtk_text_buffer_get_end_iter(buf, &iter);
    gtk_text_buffer_insert(buf, &iter, text, -1);
    gtk_text_buffer_insert(buf, &iter, "\n", -1);
}

/* строка из N пробелов — для отступов в рекурсии */
static const char *otstup(int n) {
    static char s[64];
    n = n * 2;
    if (n > 60) n = 60;
    memset(s, ' ', n);
    s[n] = '\0';
    return s;
}

/* собрать готовую вкладку: заголовок + поле объяснения + log-вид */
static GtkWidget *novaya_vkladka_log(const char *opisanie, GtkTextBuffer **out_buf) {
    GtkWidget *vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
    gtk_container_set_border_width(GTK_CONTAINER(vbox), 10);

    GtkWidget *label_opis = gtk_label_new(opisanie);
    gtk_label_set_line_wrap(GTK_LABEL(label_opis), TRUE);
    gtk_widget_set_halign(label_opis, GTK_ALIGN_START);
    gtk_box_pack_start(GTK_BOX(vbox), label_opis, FALSE, FALSE, 0);

    gtk_box_pack_start(GTK_BOX(vbox),
        gtk_separator_new(GTK_ORIENTATION_HORIZONTAL), FALSE, FALSE, 2);

    GtkWidget *scroll = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(scroll),
                                   GTK_POLICY_AUTOMATIC, GTK_POLICY_AUTOMATIC);
    gtk_widget_set_vexpand(scroll, TRUE);

    GtkWidget *textview = gtk_text_view_new();
    gtk_text_view_set_editable(GTK_TEXT_VIEW(textview), FALSE);
    gtk_text_view_set_cursor_visible(GTK_TEXT_VIEW(textview), FALSE);
    gtk_text_view_set_monospace(GTK_TEXT_VIEW(textview), TRUE);
    gtk_text_view_set_left_margin(GTK_TEXT_VIEW(textview), 6);
    gtk_text_view_set_top_margin(GTK_TEXT_VIEW(textview), 6);
    gtk_container_add(GTK_CONTAINER(scroll), textview);

    gtk_box_pack_start(GTK_BOX(vbox), scroll, TRUE, TRUE, 0);

    *out_buf = gtk_text_view_get_buffer(GTK_TEXT_VIEW(textview));
    return vbox;
}


/* ============================================================
 * ВКЛАДКА 1 — Файловые операции (fopen / fprintf / fseek / fclose)
 * ============================================================ */

static const char *PUT_FAJLA1 = "/tmp/demo_fajl.txt";
static GtkEntry      *entry_tekst1;
static GtkTextBuffer *log1;
static GtkTextBuffer *sodergimoe1;

/* перечитать файл и показать его содержимое целиком */
static void obnovit_sodergimoe1(void) {
    FILE *f = fopen(PUT_FAJLA1, "r");
    if (!f) { buf_set(sodergimoe1, "(файла ещё нет)"); return; }

    char vse[2048] = "";
    char stroka[128];
    while (fgets(stroka, sizeof(stroka), f))
        strncat(vse, stroka, sizeof(vse) - strlen(vse) - 1);
    fclose(f);

    if (vse[0] == '\0') strcpy(vse, "(файл пуст)");
    buf_set(sodergimoe1, vse);
}

static void on_dopisat1(GtkButton *b, gpointer d) {
    (void)b; (void)d;
    const char *tekst = gtk_entry_get_text(entry_tekst1);
    if (tekst[0] == '\0') { log_add(log1, "Введите текст в поле выше."); return; }

    /* режим "a" — дозапись в конец файла, файл создаётся если его нет */
    FILE *f = fopen(PUT_FAJLA1, "a");
    fprintf(f, "%s\n", tekst);
    fclose(f);

    struct stat st;
    stat(PUT_FAJLA1, &st);
    log_add(log1, "fopen(\"a\") + fprintf(\"%s\") + fclose. Размер файла: %ld байт",
            tekst, (long)st.st_size);
    obnovit_sodergimoe1();
}

static void on_ochistit1(GtkButton *b, gpointer d) {
    (void)b; (void)d;
    /* режим "w" — открыть и сразу очистить файл */
    FILE *f = fopen(PUT_FAJLA1, "w");
    fclose(f);
    log_add(log1, "fopen(\"w\") + fclose — файл очищен (режим \"w\" обрезает файл)");
    obnovit_sodergimoe1();
}

static void on_seek_start1(GtkButton *b, gpointer d) {
    (void)b; (void)d;
    FILE *f = fopen(PUT_FAJLA1, "r");
    if (!f) { log_add(log1, "Файла нет."); return; }

    fseek(f, 0, SEEK_SET);                    /* перейти в начало файла */
    long poz_do = ftell(f);
    char stroka[128];
    if (fgets(stroka, sizeof(stroka), f))
        stroka[strcspn(stroka, "\n")] = '\0';
    else
        strcpy(stroka, "(пусто)");
    long poz_posle = ftell(f);

    log_add(log1, "fseek(SEEK_SET) → позиция %ld. fgets читает: \"%s\". Новая позиция: %ld",
            poz_do, stroka, poz_posle);
    fclose(f);
}

static void on_seek_end1(GtkButton *b, gpointer d) {
    (void)b; (void)d;
    FILE *f = fopen(PUT_FAJLA1, "r");
    if (!f) { log_add(log1, "Файла нет."); return; }

    fseek(f, 0, SEEK_END);                    /* перейти в конец файла */
    long razmer = ftell(f);                   /* позиция в конце = размер файла */
    log_add(log1, "fseek(SEEK_END) + ftell() → размер файла = %ld байт", razmer);
    fclose(f);
}

static GtkWidget *sozdat_vkladku1(void) {
    GtkWidget *vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
    gtk_container_set_border_width(GTK_CONTAINER(vbox), 10);

    GtkWidget *opis = gtk_label_new(
        "Файл открывается функцией fopen(), потом в него пишут (fprintf) "
        "или из него читают (fgets), и закрывают (fclose).\n"
        "fseek() передвигает позицию в файле, ftell() показывает текущую позицию.");
    gtk_label_set_line_wrap(GTK_LABEL(opis), TRUE);
    gtk_widget_set_halign(opis, GTK_ALIGN_START);
    gtk_box_pack_start(GTK_BOX(vbox), opis, FALSE, FALSE, 0);

    /* строка ввода + кнопка "дописать" */
    GtkWidget *hbox1 = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    GtkWidget *entry = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(entry), "Введите текст строки...");
    entry_tekst1 = GTK_ENTRY(entry);
    gtk_box_pack_start(GTK_BOX(hbox1), entry, TRUE, TRUE, 0);

    GtkWidget *btn_dop = gtk_button_new_with_label("Дописать (fprintf)");
    g_signal_connect(btn_dop, "clicked", G_CALLBACK(on_dopisat1), NULL);
    gtk_box_pack_start(GTK_BOX(hbox1), btn_dop, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(vbox), hbox1, FALSE, FALSE, 0);

    /* кнопки действий */
    GtkWidget *hbox2 = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    GtkWidget *btn_clear  = gtk_button_new_with_label("Очистить (fopen \"w\")");
    GtkWidget *btn_start  = gtk_button_new_with_label("В начало (SEEK_SET)");
    GtkWidget *btn_end    = gtk_button_new_with_label("В конец (SEEK_END)");
    g_signal_connect(btn_clear, "clicked", G_CALLBACK(on_ochistit1),  NULL);
    g_signal_connect(btn_start, "clicked", G_CALLBACK(on_seek_start1), NULL);
    g_signal_connect(btn_end,   "clicked", G_CALLBACK(on_seek_end1),   NULL);
    gtk_box_pack_start(GTK_BOX(hbox2), btn_clear, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(hbox2), btn_start, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(hbox2), btn_end,   TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(vbox), hbox2, FALSE, FALSE, 0);

    /* содержимое файла прямо сейчас */
    GtkWidget *lbl_sod = gtk_label_new("Содержимое файла сейчас:");
    gtk_widget_set_halign(lbl_sod, GTK_ALIGN_START);
    gtk_box_pack_start(GTK_BOX(vbox), lbl_sod, FALSE, FALSE, 0);

    GtkWidget *scroll_sod = gtk_scrolled_window_new(NULL, NULL);
    gtk_widget_set_size_request(scroll_sod, -1, 80);
    GtkWidget *tv_sod = gtk_text_view_new();
    gtk_text_view_set_editable(GTK_TEXT_VIEW(tv_sod), FALSE);
    gtk_text_view_set_monospace(GTK_TEXT_VIEW(tv_sod), TRUE);
    gtk_container_add(GTK_CONTAINER(scroll_sod), tv_sod);
    gtk_box_pack_start(GTK_BOX(vbox), scroll_sod, FALSE, FALSE, 0);
    sodergimoe1 = gtk_text_view_get_buffer(GTK_TEXT_VIEW(tv_sod));

    /* журнал действий */
    GtkWidget *lbl_log = gtk_label_new("Журнал действий:");
    gtk_widget_set_halign(lbl_log, GTK_ALIGN_START);
    gtk_box_pack_start(GTK_BOX(vbox), lbl_log, FALSE, FALSE, 0);

    GtkWidget *scroll_log = gtk_scrolled_window_new(NULL, NULL);
    gtk_widget_set_vexpand(scroll_log, TRUE);
    GtkWidget *tv_log = gtk_text_view_new();
    gtk_text_view_set_editable(GTK_TEXT_VIEW(tv_log), FALSE);
    gtk_text_view_set_monospace(GTK_TEXT_VIEW(tv_log), TRUE);
    gtk_container_add(GTK_CONTAINER(scroll_log), tv_log);
    gtk_box_pack_start(GTK_BOX(vbox), scroll_log, TRUE, TRUE, 0);
    log1 = gtk_text_view_get_buffer(GTK_TEXT_VIEW(tv_log));

    obnovit_sodergimoe1();
    return vbox;
}


/* ============================================================
 * ВКЛАДКА 2 — Файловый дескриптор (open / write / dup / read / close)
 * ============================================================ */

static const char *PUT_FAJLA2 = "/tmp/demo_desk.txt";
static GtkEntry      *entry_tekst2;
static GtkTextBuffer *log2;
static int fd_osnovnoj = -1;
static int fd_kopiya   = -1;

static void on_open2(GtkButton *b, gpointer d) {
    (void)b; (void)d;
    fd_osnovnoj = open(PUT_FAJLA2, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    log_add(log2, "open() → дескриптор fd = %d  (число, которое выдала ОС)", fd_osnovnoj);
}

static void on_write2(GtkButton *b, gpointer d) {
    (void)b; (void)d;
    if (fd_osnovnoj == -1) { log_add(log2, "Сначала нажмите open()."); return; }
    const char *tekst = gtk_entry_get_text(entry_tekst2);
    char stroka[160];
    snprintf(stroka, sizeof(stroka), "%s\n", tekst);
    ssize_t n = write(fd_osnovnoj, stroka, strlen(stroka));
    log_add(log2, "write(fd=%d, \"%s\") → записано %zd байт", fd_osnovnoj, tekst, n);
}

static void on_dup2(GtkButton *b, gpointer d) {
    (void)b; (void)d;
    if (fd_osnovnoj == -1) { log_add(log2, "Сначала нажмите open()."); return; }
    fd_kopiya = dup(fd_osnovnoj);
    log_add(log2, "dup(%d) → fd_kopiya = %d  (второй номер, тот же файл)", fd_osnovnoj, fd_kopiya);
    const char *marker = "(эта строка записана через dup-копию)\n";
    write(fd_kopiya, marker, strlen(marker));
    log_add(log2, "write(fd_kopiya=%d, ...) — записали через копию", fd_kopiya);
}

static void on_close2(GtkButton *b, gpointer d) {
    (void)b; (void)d;
    if (fd_kopiya != -1)   { close(fd_kopiya);   log_add(log2, "close(%d) — копия закрыта", fd_kopiya); }
    if (fd_osnovnoj != -1) { close(fd_osnovnoj); log_add(log2, "close(%d) — основной закрыт", fd_osnovnoj); }
    fd_osnovnoj = -1;
    fd_kopiya   = -1;
}

static void on_read2(GtkButton *b, gpointer d) {
    (void)b; (void)d;
    int fd = open(PUT_FAJLA2, O_RDONLY);
    if (fd == -1) { log_add(log2, "open(O_RDONLY) не удался: %s", strerror(errno)); return; }
    log_add(log2, "open(O_RDONLY) → fd = %d", fd);

    char bufer[1024] = {0};
    ssize_t n = read(fd, bufer, sizeof(bufer) - 1);
    log_add(log2, "read(fd=%d) → прочитано %zd байт:", fd, n);

    char *ptr = bufer, *stroka;
    while ((stroka = strtok(ptr, "\n")) != NULL) {
        log_add(log2, "  | %s", stroka);
        ptr = NULL;
    }
    close(fd);
    log_add(log2, "close(%d)", fd);
}

static GtkWidget *sozdat_vkladku2(void) {
    GtkWidget *vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
    gtk_container_set_border_width(GTK_CONTAINER(vbox), 10);

    GtkWidget *opis = gtk_label_new(
        "Дескриптор — это просто целое число (int), которое операционная "
        "система выдаёт после open(). Через него работают низкоуровневые "
        "функции read()/write()/close(). dup() делает второй номер для того же файла.\n"
        "Нажимайте кнопки по очереди слева направо.");
    gtk_label_set_line_wrap(GTK_LABEL(opis), TRUE);
    gtk_widget_set_halign(opis, GTK_ALIGN_START);
    gtk_box_pack_start(GTK_BOX(vbox), opis, FALSE, FALSE, 0);

    GtkWidget *hbox_entry = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    GtkWidget *lbl = gtk_label_new("Текст для write():");
    GtkWidget *entry = gtk_entry_new();
    gtk_entry_set_text(GTK_ENTRY(entry), "привет из write()");
    entry_tekst2 = GTK_ENTRY(entry);
    gtk_box_pack_start(GTK_BOX(hbox_entry), lbl, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(hbox_entry), entry, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(vbox), hbox_entry, FALSE, FALSE, 0);

    GtkWidget *hbox_btn = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    GtkWidget *b1 = gtk_button_new_with_label("1. open()");
    GtkWidget *b2 = gtk_button_new_with_label("2. write()");
    GtkWidget *b3 = gtk_button_new_with_label("3. dup() + write");
    GtkWidget *b4 = gtk_button_new_with_label("4. close()");
    GtkWidget *b5 = gtk_button_new_with_label("5. open()+read()");
    g_signal_connect(b1, "clicked", G_CALLBACK(on_open2),  NULL);
    g_signal_connect(b2, "clicked", G_CALLBACK(on_write2), NULL);
    g_signal_connect(b3, "clicked", G_CALLBACK(on_dup2),   NULL);
    g_signal_connect(b4, "clicked", G_CALLBACK(on_close2), NULL);
    g_signal_connect(b5, "clicked", G_CALLBACK(on_read2),  NULL);
    gtk_box_pack_start(GTK_BOX(hbox_btn), b1, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(hbox_btn), b2, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(hbox_btn), b3, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(hbox_btn), b4, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(hbox_btn), b5, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(vbox), hbox_btn, FALSE, FALSE, 0);

    gtk_box_pack_start(GTK_BOX(vbox),
        gtk_separator_new(GTK_ORIENTATION_HORIZONTAL), FALSE, FALSE, 2);

    GtkWidget *scroll = gtk_scrolled_window_new(NULL, NULL);
    gtk_widget_set_vexpand(scroll, TRUE);
    GtkWidget *tv = gtk_text_view_new();
    gtk_text_view_set_editable(GTK_TEXT_VIEW(tv), FALSE);
    gtk_text_view_set_monospace(GTK_TEXT_VIEW(tv), TRUE);
    gtk_container_add(GTK_CONTAINER(scroll), tv);
    gtk_box_pack_start(GTK_BOX(vbox), scroll, TRUE, TRUE, 0);
    log2 = gtk_text_view_get_buffer(GTK_TEXT_VIEW(tv));

    return vbox;
}


/* ============================================================
 * ВКЛАДКА 3 — Рекурсия (факториал + обход каталогов)
 * ============================================================ */

static GtkSpinButton *spin_n3;
static GtkSpinButton *spin_glubina3;
static GtkTextBuffer *log3;
static int max_glubina3;

/* факториал с показом стека вызовов: вниз идём "->", вверх — "<-" */
static long faktorial_log(int n, int glubina) {
    log_add(log3, "%s-> faktorial(%d)", otstup(glubina), n);
    long rez;
    if (n <= 1) {
        rez = 1;
        log_add(log3, "%s<- база: faktorial(%d) = 1", otstup(glubina), n);
    } else {
        rez = n * faktorial_log(n - 1, glubina + 1);
        log_add(log3, "%s<- faktorial(%d) = %ld", otstup(glubina), n, rez);
    }
    return rez;
}

static void on_faktorial3(GtkButton *b, gpointer d) {
    (void)b; (void)d;
    buf_clear(log3);
    int n = gtk_spin_button_get_value_as_int(spin_n3);
    log_add(log3, "Считаем %d! рекурсивно:", n);
    long rez = faktorial_log(n, 0);
    log_add(log3, "\nИтог: %d! = %ld", n, rez);
}

/* рекурсивный обход каталога: база — opendir вернул NULL */
static int obhod_log(const char *put, int glubina) {
    DIR *dir = opendir(put);
    if (!dir) return 0;

    struct dirent *el;
    int schetchik = 0;

    while ((el = readdir(dir)) != NULL) {
        if (!strcmp(el->d_name, ".") || !strcmp(el->d_name, "..")) continue;

        char polnyj[512];
        snprintf(polnyj, sizeof(polnyj), "%s/%s", put, el->d_name);

        if (el->d_type == DT_DIR) {
            log_add(log3, "%s[DIR]  %s/", otstup(glubina), el->d_name);
            if (glubina < max_glubina3)
                schetchik += obhod_log(polnyj, glubina + 1);  /* рекурсивный вызов */
        } else {
            log_add(log3, "%s[FILE] %s", otstup(glubina), el->d_name);
            schetchik++;
        }
    }
    closedir(dir);
    return schetchik;
}

static void on_obhod3(GtkButton *b, gpointer d) {
    (void)b; (void)d;
    buf_clear(log3);

    /* создаём тестовые папки/файлы, если их ещё нет */
    mkdir("/tmp/demo_rek", 0755);
    mkdir("/tmp/demo_rek/papka_A", 0755);
    mkdir("/tmp/demo_rek/papka_B", 0755);
    mkdir("/tmp/demo_rek/papka_A/vnutr", 0755);
    const char *fajly[] = {
        "/tmp/demo_rek/root.txt",
        "/tmp/demo_rek/papka_A/a1.c",
        "/tmp/demo_rek/papka_A/vnutr/deep.txt",
        "/tmp/demo_rek/papka_B/b1.c",
        NULL
    };
    for (int i = 0; fajly[i]; i++) {
        FILE *f = fopen(fajly[i], "w");
        if (f) fclose(f);
    }

    max_glubina3 = gtk_spin_button_get_value_as_int(spin_glubina3);
    log_add(log3, "Обходим /tmp/demo_rek (максимальная глубина = %d):\n", max_glubina3);
    int vsego = obhod_log("/tmp/demo_rek", 0);
    log_add(log3, "\nВсего найдено файлов: %d", vsego);
}

static GtkWidget *sozdat_vkladku3(void) {
    GtkWidget *vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
    gtk_container_set_border_width(GTK_CONTAINER(vbox), 10);

    GtkWidget *opis = gtk_label_new(
        "Рекурсия — функция вызывает саму себя. Должна быть БАЗА "
        "(условие, когда вызовы прекращаются) и ШАГ (вызов с уменьшенным аргументом).\n"
        "Ниже два примера: счёт факториала и обход вложенных папок.");
    gtk_label_set_line_wrap(GTK_LABEL(opis), TRUE);
    gtk_widget_set_halign(opis, GTK_ALIGN_START);
    gtk_box_pack_start(GTK_BOX(vbox), opis, FALSE, FALSE, 0);

    GtkWidget *hbox1 = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    gtk_box_pack_start(GTK_BOX(hbox1), gtk_label_new("N:"), FALSE, FALSE, 0);
    GtkWidget *spin1 = gtk_spin_button_new_with_range(1, 12, 1);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(spin1), 5);
    spin_n3 = GTK_SPIN_BUTTON(spin1);
    gtk_box_pack_start(GTK_BOX(hbox1), spin1, FALSE, FALSE, 0);
    GtkWidget *btn_f = gtk_button_new_with_label("Посчитать N! рекурсивно");
    g_signal_connect(btn_f, "clicked", G_CALLBACK(on_faktorial3), NULL);
    gtk_box_pack_start(GTK_BOX(hbox1), btn_f, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(vbox), hbox1, FALSE, FALSE, 0);

    GtkWidget *hbox2 = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    gtk_box_pack_start(GTK_BOX(hbox2), gtk_label_new("Глубина:"), FALSE, FALSE, 0);
    GtkWidget *spin2 = gtk_spin_button_new_with_range(0, 2, 1);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(spin2), 1);
    spin_glubina3 = GTK_SPIN_BUTTON(spin2);
    gtk_box_pack_start(GTK_BOX(hbox2), spin2, FALSE, FALSE, 0);
    GtkWidget *btn_d = gtk_button_new_with_label("Обойти каталоги рекурсивно");
    g_signal_connect(btn_d, "clicked", G_CALLBACK(on_obhod3), NULL);
    gtk_box_pack_start(GTK_BOX(hbox2), btn_d, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(vbox), hbox2, FALSE, FALSE, 0);

    gtk_box_pack_start(GTK_BOX(vbox),
        gtk_separator_new(GTK_ORIENTATION_HORIZONTAL), FALSE, FALSE, 2);

    GtkWidget *scroll = gtk_scrolled_window_new(NULL, NULL);
    gtk_widget_set_vexpand(scroll, TRUE);
    GtkWidget *tv = gtk_text_view_new();
    gtk_text_view_set_editable(GTK_TEXT_VIEW(tv), FALSE);
    gtk_text_view_set_monospace(GTK_TEXT_VIEW(tv), TRUE);
    gtk_container_add(GTK_CONTAINER(scroll), tv);
    gtk_box_pack_start(GTK_BOX(vbox), scroll, TRUE, TRUE, 0);
    log3 = gtk_text_view_get_buffer(GTK_TEXT_VIEW(tv));

    return vbox;
}


/* ============================================================
 * ВКЛАДКА 4 — Каталоги (opendir / readdir / closedir / mkdir)
 * ============================================================ */

static const char *PUT_KATALOGA4 = "/tmp/demo_katalog";
static GtkEntry      *entry_imya4;
static GtkTextBuffer *log4;

static void on_sozdat_fajl4(GtkButton *b, gpointer d) {
    (void)b; (void)d;
    mkdir(PUT_KATALOGA4, 0755);
    const char *imya = gtk_entry_get_text(entry_imya4);
    if (imya[0] == '\0') { log_add(log4, "Введите имя файла."); return; }

    char put[256];
    snprintf(put, sizeof(put), "%s/%s", PUT_KATALOGA4, imya);
    FILE *f = fopen(put, "w");
    if (f) { fprintf(f, "тестовый файл\n"); fclose(f); }
    log_add(log4, "Создан файл: %s", put);
}

static void on_sozdat_podkatalog4(GtkButton *b, gpointer d) {
    (void)b; (void)d;
    mkdir(PUT_KATALOGA4, 0755);
    const char *imya = gtk_entry_get_text(entry_imya4);
    if (imya[0] == '\0') { log_add(log4, "Введите имя каталога."); return; }

    char put[256];
    snprintf(put, sizeof(put), "%s/%s", PUT_KATALOGA4, imya);
    if (mkdir(put, 0755) == 0)
        log_add(log4, "mkdir(\"%s\") — каталог создан", put);
    else
        log_add(log4, "mkdir: %s", strerror(errno));
}

static void on_pokazat4(GtkButton *b, gpointer d) {
    (void)b; (void)d;
    buf_clear(log4);
    mkdir(PUT_KATALOGA4, 0755);

    DIR *dir = opendir(PUT_KATALOGA4);
    if (!dir) { log_add(log4, "opendir: %s", strerror(errno)); return; }
    log_add(log4, "opendir(\"%s\") — открыт", PUT_KATALOGA4);
    log_add(log4, "%-4s %-6s %-20s %s", "№", "тип", "имя", "размер");

    struct dirent *el;
    int n = 0;
    while ((el = readdir(dir)) != NULL) {
        /* "." и ".." — особые записи, их пропускаем */
        if (!strcmp(el->d_name, ".") || !strcmp(el->d_name, "..")) continue;

        const char *tip = el->d_type == DT_DIR ? "DIR" :
                          el->d_type == DT_REG ? "REG" : "?";
        char polnyj[512];
        snprintf(polnyj, sizeof(polnyj), "%s/%s", PUT_KATALOGA4, el->d_name);
        struct stat st;
        stat(polnyj, &st);

        log_add(log4, "%-4d %-6s %-20s %ld байт", ++n, tip, el->d_name, (long)st.st_size);
    }
    closedir(dir);
    log_add(log4, "\nclosedir(). Всего элементов: %d", n);
}

static GtkWidget *sozdat_vkladku4(void) {
    GtkWidget *vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
    gtk_container_set_border_width(GTK_CONTAINER(vbox), 10);

    GtkWidget *opis = gtk_label_new(
        "opendir() открывает каталог как поток. readdir() отдаёт элементы "
        "один за другим (struct dirent), пока не вернёт NULL. closedir() "
        "закрывает поток. Создайте файлы/каталоги и посмотрите список.");
    gtk_label_set_line_wrap(GTK_LABEL(opis), TRUE);
    gtk_widget_set_halign(opis, GTK_ALIGN_START);
    gtk_box_pack_start(GTK_BOX(vbox), opis, FALSE, FALSE, 0);

    GtkWidget *hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    GtkWidget *entry = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(entry), "имя_файла.txt");
    entry_imya4 = GTK_ENTRY(entry);
    gtk_box_pack_start(GTK_BOX(hbox), entry, TRUE, TRUE, 0);

    GtkWidget *btn_file = gtk_button_new_with_label("Создать файл");
    GtkWidget *btn_dir  = gtk_button_new_with_label("Создать подкаталог");
    g_signal_connect(btn_file, "clicked", G_CALLBACK(on_sozdat_fajl4), NULL);
    g_signal_connect(btn_dir,  "clicked", G_CALLBACK(on_sozdat_podkatalog4), NULL);
    gtk_box_pack_start(GTK_BOX(hbox), btn_file, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(hbox), btn_dir, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(vbox), hbox, FALSE, FALSE, 0);

    GtkWidget *btn_show = gtk_button_new_with_label("Показать содержимое каталога (opendir+readdir)");
    g_signal_connect(btn_show, "clicked", G_CALLBACK(on_pokazat4), NULL);
    gtk_box_pack_start(GTK_BOX(vbox), btn_show, FALSE, FALSE, 0);

    gtk_box_pack_start(GTK_BOX(vbox),
        gtk_separator_new(GTK_ORIENTATION_HORIZONTAL), FALSE, FALSE, 2);

    GtkWidget *scroll = gtk_scrolled_window_new(NULL, NULL);
    gtk_widget_set_vexpand(scroll, TRUE);
    GtkWidget *tv = gtk_text_view_new();
    gtk_text_view_set_editable(GTK_TEXT_VIEW(tv), FALSE);
    gtk_text_view_set_monospace(GTK_TEXT_VIEW(tv), TRUE);
    gtk_container_add(GTK_CONTAINER(scroll), tv);
    gtk_box_pack_start(GTK_BOX(vbox), scroll, TRUE, TRUE, 0);
    log4 = gtk_text_view_get_buffer(GTK_TEXT_VIEW(tv));

    return vbox;
}


/* ============================================================
 * ВКЛАДКА 5 — Вариадические функции + аргументы командной строки
 * ============================================================ */

static GtkSpinButton *spin_n1_5, *spin_n2_5, *spin_n3_5;
static GtkEntry       *entry_param5;
static GtkTextBuffer  *log5;

/* вариадическая функция: сумма n чисел */
static long summa(int n, ...) {
    va_list args;
    va_start(args, n);
    long s = 0;
    for (int i = 0; i < n; i++)
        s += va_arg(args, int);
    va_end(args);
    return s;
}

/* ещё одна вариадическая функция: максимум из n чисел */
static int maksimum(int n, ...) {
    va_list args;
    va_start(args, n);
    int m = va_arg(args, int);
    for (int i = 1; i < n; i++) {
        int x = va_arg(args, int);
        if (x > m) m = x;
    }
    va_end(args);
    return m;
}

static void on_summa5(GtkButton *b, gpointer d) {
    (void)b; (void)d;
    int a = gtk_spin_button_get_value_as_int(spin_n1_5);
    int c = gtk_spin_button_get_value_as_int(spin_n2_5);
    int e = gtk_spin_button_get_value_as_int(spin_n3_5);
    log_add(log5, "summa(3, %d, %d, %d) = %ld", a, c, e, summa(3, a, c, e));
}

static void on_maksimum5(GtkButton *b, gpointer d) {
    (void)b; (void)d;
    int a = gtk_spin_button_get_value_as_int(spin_n1_5);
    int c = gtk_spin_button_get_value_as_int(spin_n2_5);
    int e = gtk_spin_button_get_value_as_int(spin_n3_5);
    log_add(log5, "maksimum(3, %d, %d, %d) = %d", a, c, e, maksimum(3, a, c, e));
}

/* разбор параметров вида --klyuch znachenie из обычной строки */
static void on_razobrat5(GtkButton *b, gpointer d) {
    (void)b; (void)d;
    const char *vvod = gtk_entry_get_text(entry_param5);
    char kopiya[256];
    strncpy(kopiya, vvod, sizeof(kopiya) - 1);
    kopiya[sizeof(kopiya) - 1] = '\0';

    /* делим строку на "слова" — как argv */
    char *slova[32];
    int kol = 0;
    char *tok = strtok(kopiya, " ");
    while (tok && kol < 32) { slova[kol++] = tok; tok = strtok(NULL, " "); }

    log_add(log5, "Строка разбита на %d токенов (как argv):", kol);
    for (int i = 0; i < kol; i++)
        log_add(log5, "  [%d] = \"%s\"", i, slova[i]);

    log_add(log5, "Ищем параметры вида --ключ значение:");
    int najdeno = 0;
    for (int i = 0; i + 1 < kol; i++) {
        if (slova[i][0] == '-' && slova[i][1] == '-') {
            log_add(log5, "  --%-10s = \"%s\"", slova[i] + 2, slova[i + 1]);
            najdeno++;
            i++;
        }
    }
    if (!najdeno) log_add(log5, "  (параметры не найдены)");
}

static GtkWidget *sozdat_vkladku5(void) {
    GtkWidget *vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
    gtk_container_set_border_width(GTK_CONTAINER(vbox), 10);

    GtkWidget *opis = gtk_label_new(
        "Вариадическая функция принимает переменное число аргументов через "
        "\"...\" — внутри это разбирается макросами va_list/va_start/va_arg/va_end.\n"
        "argc/argv — аргументы, с которыми запущена программа из терминала.");
    gtk_label_set_line_wrap(GTK_LABEL(opis), TRUE);
    gtk_widget_set_halign(opis, GTK_ALIGN_START);
    gtk_box_pack_start(GTK_BOX(vbox), opis, FALSE, FALSE, 0);

    /* три числа + summa/maksimum */
    GtkWidget *hbox1 = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    GtkWidget *s1 = gtk_spin_button_new_with_range(-1000, 1000, 1);
    GtkWidget *s2 = gtk_spin_button_new_with_range(-1000, 1000, 1);
    GtkWidget *s3 = gtk_spin_button_new_with_range(-1000, 1000, 1);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(s1), 10);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(s2), 20);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(s3), 30);
    spin_n1_5 = GTK_SPIN_BUTTON(s1);
    spin_n2_5 = GTK_SPIN_BUTTON(s2);
    spin_n3_5 = GTK_SPIN_BUTTON(s3);
    gtk_box_pack_start(GTK_BOX(hbox1), s1, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(hbox1), s2, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(hbox1), s3, TRUE, TRUE, 0);
    GtkWidget *btn_sum = gtk_button_new_with_label("Сумма");
    GtkWidget *btn_max = gtk_button_new_with_label("Максимум");
    g_signal_connect(btn_sum, "clicked", G_CALLBACK(on_summa5),    NULL);
    g_signal_connect(btn_max, "clicked", G_CALLBACK(on_maksimum5), NULL);
    gtk_box_pack_start(GTK_BOX(hbox1), btn_sum, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(hbox1), btn_max, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(vbox), hbox1, FALSE, FALSE, 0);

    gtk_box_pack_start(GTK_BOX(vbox),
        gtk_separator_new(GTK_ORIENTATION_HORIZONTAL), FALSE, FALSE, 2);

    /* разбор параметров */
    GtkWidget *lbl_par = gtk_label_new("Строка параметров (как если бы это была командная строка):");
    gtk_widget_set_halign(lbl_par, GTK_ALIGN_START);
    gtk_box_pack_start(GTK_BOX(vbox), lbl_par, FALSE, FALSE, 0);

    GtkWidget *hbox2 = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    GtkWidget *entry = gtk_entry_new();
    gtk_entry_set_text(GTK_ENTRY(entry), "--imya Ivan --god 2003");
    entry_param5 = GTK_ENTRY(entry);
    gtk_box_pack_start(GTK_BOX(hbox2), entry, TRUE, TRUE, 0);
    GtkWidget *btn_parse = gtk_button_new_with_label("Разобрать параметры");
    g_signal_connect(btn_parse, "clicked", G_CALLBACK(on_razobrat5), NULL);
    gtk_box_pack_start(GTK_BOX(hbox2), btn_parse, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(vbox), hbox2, FALSE, FALSE, 0);

    gtk_box_pack_start(GTK_BOX(vbox),
        gtk_separator_new(GTK_ORIENTATION_HORIZONTAL), FALSE, FALSE, 2);

    GtkWidget *scroll = gtk_scrolled_window_new(NULL, NULL);
    gtk_widget_set_vexpand(scroll, TRUE);
    GtkWidget *tv = gtk_text_view_new();
    gtk_text_view_set_editable(GTK_TEXT_VIEW(tv), FALSE);
    gtk_text_view_set_monospace(GTK_TEXT_VIEW(tv), TRUE);
    gtk_container_add(GTK_CONTAINER(scroll), tv);
    gtk_box_pack_start(GTK_BOX(vbox), scroll, TRUE, TRUE, 0);
    log5 = gtk_text_view_get_buffer(GTK_TEXT_VIEW(tv));

    /* показать реальные argc/argv, с которыми запущена программа */
    log_add(log5, "Реальные argc/argv этой программы:");
    log_add(log5, "  argc = %d", g_argc);
    for (int i = 0; i < g_argc; i++)
        log_add(log5, "  argv[%d] = \"%s\"", i, g_argv[i]);
    log_add(log5, "");

    return vbox;
}


/* ============================================================
 * Главное окно: вкладки (GtkNotebook)
 * ============================================================ */

static void sozdat_okno(GtkApplication *app, gpointer d) {
    (void)d;

    GtkWidget *okno = gtk_application_window_new(app);
    gtk_window_set_title(GTK_WINDOW(okno), "Темы по языку Си — интерактивная демонстрация");
    gtk_window_set_default_size(GTK_WINDOW(okno), 760, 560);
    gtk_container_set_border_width(GTK_CONTAINER(okno), 6);

    GtkWidget *notebook = gtk_notebook_new();
    gtk_container_add(GTK_CONTAINER(okno), notebook);

    gtk_notebook_append_page(GTK_NOTEBOOK(notebook), sozdat_vkladku1(),
                             gtk_label_new("1-2. Файлы"));
    gtk_notebook_append_page(GTK_NOTEBOOK(notebook), sozdat_vkladku2(),
                             gtk_label_new("3. Дескриптор"));
    gtk_notebook_append_page(GTK_NOTEBOOK(notebook), sozdat_vkladku3(),
                             gtk_label_new("4. Рекурсия"));
    gtk_notebook_append_page(GTK_NOTEBOOK(notebook), sozdat_vkladku4(),
                             gtk_label_new("5-6. Каталоги"));
    gtk_notebook_append_page(GTK_NOTEBOOK(notebook), sozdat_vkladku5(),
                             gtk_label_new("7-8. Вариадик/argv"));

    gtk_widget_show_all(okno);
}

int main(int argc, char *argv[]) {
    g_argc = argc;
    g_argv = argv;

    GtkApplication *app = gtk_application_new("ru.demo.si", G_APPLICATION_FLAGS_NONE);
    g_signal_connect(app, "activate", G_CALLBACK(sozdat_okno), NULL);
    int status = g_application_run(G_APPLICATION(app), argc, argv);
    g_object_unref(app);
    return status;
}
