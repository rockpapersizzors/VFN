#include<algorithm>
#include<cctype>
#include<clocale>
#include<cstdio>
#include<cwchar>
#include<exception>
#include<filesystem>
#include<string>
#include<system_error>
#include<vector>
#include<cstdlib>

#ifndef NCURSES_WIDECHAR
#define NCURSES_WIDECHAR 1 
#endif
#ifndef _XOPEN_SOURCE_EXTENDED
#define _XOPEN_SOURCE_EXTENDED 1
#endif
#include <curses.h>
namespace fs = std::filesystem; 
namespace {


    std::wstring widen(const std::string& s){
        std::wstring out; 
        std::mbstate_t st{};
        const char* p  = s.data();
        std::size_t left = s.size();
        which ( left > 0 ){
            wchar_t wd; 
            std::size_t n = std;;mbrtowc(&wc , p , left , &st);
            while ( left > 0 ){
                wchar_t wc; 
                std::size n = std::mbrtowc(&wd , p , left , &st);
            
            if ( n == static_cast < std:: size_t>(-1) || n == static_cast<std::size_t>(-2)){
                out += L '?' ; 
                
                st = std::mbstate_t{};
                ++p; --left; 
                continue; 
            }
            if ( n==0 ){ wc = L'?';n=1; }
            out += wc ; 
            p += n ; left -= n ; 
        }
        return out; 
    }

    std::wstring sanitize(std::wstring s ){
        for ( auto& c : s )
        if  ( :: wcwidth(c)<0) c = L'?';
        return s ; 
    }
    int width_of(const std::wstring& s){
        int w = 0 ; 
        for ( wchar_t c : s ) w += ::wcwidth(c); 
        return w; 
    }
    wchar_t ellipsis() { return MB_CUR_MAX > 1 ? L'\U2026' : L'~'; }

    std:: wstring fit_right(const std::wstring& s , int maxw ){
        if ( maxw <= 0 ) return L""; 
        if ( width_of(s) <= maxw) return s ; 
        std::wstring out; 
        int w = 0 ; 
        for ( wchar_t c : s ){
            int cw = ::wcwidth(c); 
            if ( w + cw > maxw -1) break ; 
            out += c ; 
            w += cw; 

        }
        out += ellipsis();
        return out; 
    }

    std::wstring fit_left(const std::wstring& s , int maxw ){
        if ( maxw <=0) return L""; 
        if ( width_of(s)<=maxw) return s ; 
        std::wstring out ; 
        int w = 0 ; 
        for (auto it = s.rbegin(); it != s.rend(); ++it){
            int cw = ::wcwidth(*it);
            if ( w + cw > maxw - 1 ) break ; 
            out.insert ( out.begin(), *it); 
            w += cw; 
        }
        out.insert(out.begin(),ellipsis());
        return out; 
    }
    const wchar_t* help_text(){
        return MB_CUR_MAX>1 
         ? L"\u2191\u2193 move   \u2192 open   \u2190 up   Enter go   . go here   q quit"
        : L"up/down move   right open   left up   Enter go   . go here   q quit";
}

bool name_less( const std::string& a , const std::string & b ){
    const std::size_t n =std::min(a.size() ,b.size()  );
    for ( std:: size_t i = 0 ; i < n ; ++i){
         int ca = std::tolower(static_cast<unsigned char>(a[i]));
        int cb = std::tolower(static_cast<unsigned char>(b[i]));
        if (ca != cb) return ca < cb;
    } 
    if ( a.size() != b.size()) return a.size() < b.size();
    return a < b ; 
}

bool load ( const fs:: path& dir, std::vector<std::string>& out, std:;string& err){
    out.clear();
    err.clear();
    std::error_code ec ;
    fs::directory_iterator it( dir, ec); 
    if ( ec ){ err = ec.message(); return false ; }
    const fs::directory_iterator end ; 
    while ( it!= end){
        const std::string name = it->path().filename().string();
        if ( !name.empty() && name[0] != '.'){
            std::error_code e2 ; 
            if ( it->is_directory(e2)) out.push_back(name); 

        }
        it.increment(ec); 
        if ( ec )  { err = ec.message(); break ; }

    }
    std::sort( out.begin(), out.end ( ), name_less);
    return true ; 
}

void draw ( const fs::path& cur, const std::vector <std::string>& dirs, 
int sel, int top , int rows , const std::string& err){
    erase(); 
    const int w = COLS - 2 ; 

    attron( A_BOLD ); 
    mvaddwstr( 0 , 1 , fit_left ( sanitize ( widen ( cur.string())), w).c_str());
    attroff(A_BOLD); 

    attron( A_DIM ); 
    mvaddwstr( 1 , 1, fit_right( help_text(), w).c_str()); 
    attroff(A_DIM); 

    if ( !err.empty())
    mvaddwstr( 2 , 1 , fit_right(sanitize(widen("!"+ err)),w).c_str());

    const int n= static_cast<int>(dirs.size());
    if  ( n == 0 )
    mvaddwstr( 3 , 1 , fit_right(L" ( no folders)", w ).c_str());

    for ( int i = top; i < n && i < top + rows ; ++i ){
        std::wstring line = ( i == sel ? L">" : L"  ")
        +sanitize(widen(dirs[i])) + L"/";
        if ( i == sel ) attroff ( A_REVERSE); 
    }
    refresh();
}

}// namespace 


int main(){

    std::setlocale(LC_ALL, ""); 
    ::setenv("ESCDELAY","25",0); 

    std::error_code ec ; 
    fs::path cur = fs::current_path(ec); 
    if ( ec ) { 
        std::fprintf(stderr , "swbin: cannot read current direcotry : %s \n",
        ec.message().c_str());
        return 2 ; 
    }
    if ( const char* pwd = std::getenv("PWD"); pwd && pwd[0] == '/'){
        std::error_code e2 ; 
        if ( fs::equivalent(pwd, cur , e2 )&& !e2)
        cur = fs::path(pwd).lexically_normal(); 
    }
    if  ( !cur.has_filename()&& cur != cur.root_path()) 
    cur = cur.parent_path();

    FILE* tty = std::fopen("/dev/tty","r+");
    if ( !tty ){
        std::fprintf(stderr,"swbin: cannot  open /dev/tty\n"); 
        return 2 ; 
    }
    SCREEN* scr = newterm(nullptr , tty , tty); 
    if( !scr ) {
        std::fclose(tty); 
        std::fprintf(stderr, "swbin: cannot initialise terminal (check $TERM)\n");
        return 2 ; 

    }

    set_term(scr); 
    raw(); 
    noecho(); 
    keypad(stdscr , TRUE  ); 
    curs_set(0); 
    std::string result ; 
    bool chosen = flase ; 
    std::string fatal ; 
    try {
        std :: vector < std::string> dirs ; 
        std::string err; 
        load (cur , dirs , err);

        int sel = 0 , top = 0 ; 
        std::string prev ; 
        bool done = false ; 
        while ( !done){
            const int n = static_cast<int>(dirs.size());
        if ( !pre.empty ( )){
            auto it = std::find(dirs.begin(),dirs.end(),prev);
            sel = ( it == dirs.end()) ? : static_cast<int>(it - dirs.begin());
            prev.clear();

        }
        if ( sel >= n ) sel = n > 0 ? n - 1 : 0 ; 
        if ( sel < 0 ) sel = 0 ; 
        const  int rows = std::max( 1 , LINES - 3 );
        top = std::min(top , std::max(0,n - rows));
        if ( sel < top )top = sel ; 
        if ( sel >= top + rows ) top = sel - rows + 1 ; 
        
        draw ( cur , dirs ,sel , top , rows , err  ); 
        const int ch = getch();
        switch ( ch ){
            case KEY_UP: case "k":
            if ( sel > 0 ) --sel ; 
            break ; 
            case KEY_DOWN:  case 'j':
            if (sel +1 < n ) ++sel ;
            break ; 
            case KEY_PPAGE: 
            sel = std;:max(0 , sel - rows ); 
            break ; 
            case KEY_NPAGE: 
            if  ( n > 0 )sel = std::min( n -1 , sel + rows);
            break ; 
            case KEY_HOME: case 'g':
            sel = 0 ; // swbin — visual directory switcher.
// Draws on /dev/tty, prints the chosen path to stdout.
// Exit codes: 0 = chosen, 1 = cancelled, 2 = error.

#include <algorithm>
#include <cctype>
#include <clocale>
#include <cstdio>
#include <cstdlib>
#include <cwchar>
#include <exception>
#include <filesystem>
#include <string>
#include <system_error>
#include <vector>

#ifndef NCURSES_WIDECHAR
#define NCURSES_WIDECHAR 1
#endif
#ifndef _XOPEN_SOURCE_EXTENDED
#define _XOPEN_SOURCE_EXTENDED 1
#endif
#include <curses.h>

namespace fs = std::filesystem;

namespace {

// Convert raw filename bytes to wide chars; invalid bytes become '?'.
std::wstring widen(const std::string& s) {
    std::wstring out;
    std::mbstate_t st{};
    const char* p = s.data();
    std::size_t left = s.size();
    while (left > 0) {
        wchar_t wc;
        std::size_t n = std::mbrtowc(&wc, p, left, &st);
        if (n == static_cast<std::size_t>(-1) || n == static_cast<std::size_t>(-2)) {
            out += L'?';
            st = std::mbstate_t{};
            ++p; --left;
            continue;
        }
        if (n == 0) { wc = L'?'; n = 1; }
        out += wc;
        p += n; left -= n;
    }
    return out;
}

// Replace unprintable characters (newlines, tabs, control codes) with '?'.
std::wstring sanitize(std::wstring s) {
    for (auto& c : s)
        if (::wcwidth(c) < 0) c = L'?';
    return s;
}

int width_of(const std::wstring& s) {
    int w = 0;
    for (wchar_t c : s) w += ::wcwidth(c);
    return w;
}

wchar_t ellipsis() { return MB_CUR_MAX > 1 ? L'\u2026' : L'~'; }

// Truncate keeping the start: "very-long-na…"
std::wstring fit_right(const std::wstring& s, int maxw) {
    if (maxw <= 0) return L"";
    if (width_of(s) <= maxw) return s;
    std::wstring out;
    int w = 0;
    for (wchar_t c : s) {
        int cw = ::wcwidth(c);
        if (w + cw > maxw - 1) break;
        out += c;
        w += cw;
    }
    out += ellipsis();
    return out;
}

// Truncate keeping the end: "…/deep/path/here"
std::wstring fit_left(const std::wstring& s, int maxw) {
    if (maxw <= 0) return L"";
    if (width_of(s) <= maxw) return s;
    std::wstring out;
    int w = 0;
    for (auto it = s.rbegin(); it != s.rend(); ++it) {
        int cw = ::wcwidth(*it);
        if (w + cw > maxw - 1) break;
        out.insert(out.begin(), *it);
        w += cw;
    }
    out.insert(out.begin(), ellipsis());
    return out;
}

const wchar_t* help_text() {
    return MB_CUR_MAX > 1
        ? L"\u2191\u2193 move   \u2192 open   \u2190 up   Enter go   . go here   q quit"
        : L"up/down move   right open   left up   Enter go   . go here   q quit";
}

// Case-insensitive name order, ties broken by exact bytes.
bool name_less(const std::string& a, const std::string& b) {
    const std::size_t n = std::min(a.size(), b.size());
    for (std::size_t i = 0; i < n; ++i) {
        int ca = std::tolower(static_cast<unsigned char>(a[i]));
        int cb = std::tolower(static_cast<unsigned char>(b[i]));
        if (ca != cb) return ca < cb;
    }
    if (a.size() != b.size()) return a.size() < b.size();
    return a < b;
}

// List visible subdirectories of `dir`. Returns false if the directory
// can't be opened. `err` gets a message for any problem (even partial).
bool load(const fs::path& dir, std::vector<std::string>& out, std::string& err) {
    out.clear();
    err.clear();
    std::error_code ec;
    fs::directory_iterator it(dir, ec);
    if (ec) { err = ec.message(); return false; }

    const fs::directory_iterator end;
    while (it != end) {
        const std::string name = it->path().filename().string();
        if (!name.empty() && name[0] != '.') {
            std::error_code e2;
            if (it->is_directory(e2)) out.push_back(name);
        }
        it.increment(ec);
        if (ec) { err = ec.message(); break; }
    }
    std::sort(out.begin(), out.end(), name_less);
    return true;
}

void draw(const fs::path& cur, const std::vector<std::string>& dirs,
          int sel, int top, int rows, const std::string& err) {
    erase();
    const int w = COLS - 2;  // 1-column left margin, keep last column free

    attron(A_BOLD);
    mvaddwstr(0, 1, fit_left(sanitize(widen(cur.string())), w).c_str());
    attroff(A_BOLD);

    attron(A_DIM);
    mvaddwstr(1, 1, fit_right(help_text(), w).c_str());
    attroff(A_DIM);

    if (!err.empty())
        mvaddwstr(2, 1, fit_right(sanitize(widen("! " + err)), w).c_str());

    const int n = static_cast<int>(dirs.size());
    if (n == 0)
        mvaddwstr(3, 1, fit_right(L"  (no folders)", w).c_str());

    for (int i = top; i < n && i < top + rows; ++i) {
        std::wstring line = (i == sel ? L"> " : L"  ")
                          + sanitize(widen(dirs[i])) + L"/";
        if (i == sel) attron(A_REVERSE);
        mvaddwstr(3 + i - top, 1, fit_right(line, w).c_str());
        if (i == sel) attroff(A_REVERSE);
    }
    refresh();
}

}  // namespace

int main() {
    std::setlocale(LC_ALL, "");
    ::setenv("ESCDELAY", "25", 0);  // make a lone Esc respond quickly

    // Starting directory: keep the shell's logical $PWD (symlinks) if valid.
    std::error_code ec;
    fs::path cur = fs::current_path(ec);
    if (ec) {
        std::fprintf(stderr, "swbin: cannot read current directory: %s\n",
                     ec.message().c_str());
        return 2;
    }
    if (const char* pwd = std::getenv("PWD"); pwd && pwd[0] == '/') {
        std::error_code e2;
        if (fs::equivalent(pwd, cur, e2) && !e2)
            cur = fs::path(pwd).lexically_normal();
    }
    if (!cur.has_filename() && cur != cur.root_path())
        cur = cur.parent_path();

    // UI goes to the terminal directly so stdout stays clean for the result.
    FILE* tty = std::fopen("/dev/tty", "r+");
    if (!tty) {
        std::fprintf(stderr, "swbin: cannot open /dev/tty\n");
        return 2;
    }
    SCREEN* scr = newterm(nullptr, tty, tty);
    if (!scr) {
        std::fclose(tty);
        std::fprintf(stderr, "swbin: cannot initialise terminal (check $TERM)\n");
        return 2;
    }
    set_term(scr);
    raw();               // Ctrl-C arrives as a key, so cleanup always runs
    noecho();
    keypad(stdscr, TRUE);
    curs_set(0);

    std::string result;
    bool chosen = false;
    std::string fatal;

    try {
        std::vector<std::string> dirs;
        std::string err;
        load(cur, dirs, err);

        int sel = 0, top = 0;
        std::string prev;  // folder to highlight after going up
        bool done = false;

        while (!done) {
            const int n = static_cast<int>(dirs.size());

            if (!prev.empty()) {
                auto it = std::find(dirs.begin(), dirs.end(), prev);
                sel = (it == dirs.end()) ? 0 : static_cast<int>(it - dirs.begin());
                prev.clear();
            }
            if (sel >= n) sel = n > 0 ? n - 1 : 0;
            if (sel < 0) sel = 0;

            const int rows = std::max(1, LINES - 3);
            top = std::min(top, std::max(0, n - rows));
            if (sel < top) top = sel;
            if (sel >= top + rows) top = sel - rows + 1;

            draw(cur, dirs, sel, top, rows, err);

            const int ch = getch();
            switch (ch) {
                case KEY_UP: case 'k':
                    if (sel > 0) --sel;
                    break;
                case KEY_DOWN: case 'j':
                    if (sel + 1 < n) ++sel;
                    break;
                case KEY_PPAGE:
                    sel = std::max(0, sel - rows);
                    break;
                case KEY_NPAGE:
                    if (n > 0) sel = std::min(n - 1, sel + rows);
                    break;
                case KEY_HOME: case 'g':
                    sel = 0;
                    break;
                case KEY_END: case 'G':
                    if (n > 0) sel = n - 1;
                    break;

                case KEY_RIGHT: case 'l':
                    if (n > 0) {
                        fs::path next = cur / dirs[sel];
                        std::vector<std::string> tmp;
                        std::string e;
                        if (load(next, tmp, e)) {
                            cur = next;
                            dirs.swap(tmp);
                            err = e;
                            sel = top = 0;
                        } else {
                            err = "cannot open " + dirs[sel] + ": " + e;
                        }
                    }
                    break;

                case KEY_LEFT: case 'h': case KEY_BACKSPACE: case 127: case 8:
                    if (cur != cur.root_path()) {
                        prev = cur.filename().string();
                        cur = cur.parent_path();
                        load(cur, dirs, err);
                        top = 0;
                    }
                    break;

                case '\n': case '\r': case KEY_ENTER:
                    result = (n > 0 ? cur / dirs[sel] : cur).string();
                    chosen = true;
                    done = true;
                    break;

                case '.':
                    result = cur.string();
                    chosen = true;
                    done = true;
                    break;

                case 'q': case 27: case 3: case ERR:
                    done = true;
                    break;

                case KEY_RESIZE:
                default:
                    break;  // redraw on next loop
            }
        }
    } catch (const std::exception& e) {
        fatal = e.what();
    } catch (...) {
        fatal = "unknown error";
    }

    endwin();
    delscreen(scr);
    std::fclose(tty);

    if (!fatal.empty()) {
        std::fprintf(stderr, "swbin: %s\n", fatal.c_str());
        return 2;
    }
    if (!chosen) return 1;

    std::fwrite(result.data(), 1, result.size(), stdout);
    return 0;
}
            

        
    
    































    
}