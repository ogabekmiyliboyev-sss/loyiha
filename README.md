# Mini Shell (C tilida)

**Fan:** Operatsion tizimlar
**Topshiriq:** 4-topshiriq (Erkin mavzu)
**F.I.Sh:** MIyliboyev Og'abek
**Guruh:** SRM001-3
**O'qituvchi:** Bekimmetova Durdona
**Mavzu:** Mini shell (jarayonlar: `fork()`, `exec()`, `wait()`)

## Qisqa tavsif

Bu dastur C tilida yozilgan oddiy buyruqlar interpretatori (mini shell). U Linux'dagi
`bash` ning soddalashtirilgan ko'rinishi bo'lib, operatsion tizimning jarayonlar bilan
ishlash mexanizmlarini amalda ko'rsatadi:

| Imkoniyat | Ishlatilgan tizim chaqiruvi |
|-----------|-----------------------------|
| Buyruq uchun yangi jarayon yaratish | `fork()` |
| Dasturni ishga tushirish | `execvp()` |
| Bola jarayon tugashini kutish | `waitpid()` |
| Pipe (`a \| b`) | `pipe()`, `dup2()` |
| Yo'naltirish (`>`, `>>`, `<`) | `open()`, `dup2()` |
| Fon rejimi (`&`) | `fork()` + `waitpid(WNOHANG)` |
| Papka almashtirish (`cd`) | `chdir()` |
| Ctrl+C ni boshqarish | `signal()` |

## Ishga tushirish

Linux (yoki WSL / macOS) kerak bo'ladi.

```bash
make        # kompilyatsiya
./main      # ishga tushirish
```

Makefile ishlatmasdan:

```bash
gcc main.c -o main
```

Tozalash: `make clean`

## Ishlatish misollari

```text
mini-shell:/home/user$ ls -l
mini-shell:/home/user$ ls | grep c | wc -l
mini-shell:/home/user$ echo salom > fayl.txt
mini-shell:/home/user$ cat < fayl.txt
mini-shell:/home/user$ echo yana >> fayl.txt
mini-shell:/home/user$ sleep 5 &
mini-shell:/home/user$ cd /tmp
mini-shell:/tmp$ help
mini-shell:/tmp$ exit
```

**Ichki buyruqlar:** `cd [papka]`, `help`, `exit`

> Eslatma: `|`, `<`, `>`, `>>`, `&` belgilari atrofida bo'sh joy bo'lishi kerak
> (masalan `ls | wc -l`, `ls|wc -l` emas).

## Dastur qanday ishlaydi

1. Shell foydalanuvchidan qator o'qiydi (`fgets`).
2. Qatorni so'zlarga ajratadi va `|` belgisi bo'yicha buyruqlarga bo'ladi.
3. Agar buyruq ichki bo'lsa (`cd`, `exit`, `help`), shell o'zi bajaradi.
4. Aks holda har bir buyruq uchun `fork()` bilan bola jarayon yaratiladi.
   Bola jarayonda pipe va fayl yo'naltirishlari `dup2()` bilan sozlanadi, so'ng
   `execvp()` dasturni ishga tushiradi.
5. Ota jarayon (shell) `waitpid()` bilan bolalar tugashini kutadi. Agar buyruq
   oxirida `&` bo'lsa, kutmaydi va keyingi buyruqni qabul qiladi.

## Fayllar

- `main.c` - dastur kodi
- `Makefile` - kompilyatsiya uchun
- `README.md` - shu fayl
"# loyiha" 
