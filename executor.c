#include "fwz.h"
#include <sys/stat.h>

// Forward declaration
extern void strip_quotes(char *s);
extern void var_interpolate(FWZVars *v, const char *src, char *dst, int dstlen);

// ─────────────────────────────────────────────
//  COLOR PARSER
// ─────────────────────────────────────────────

static void parse_color(const char *args, int *r, int *g, int *b) {
    char up[FWZ_MAX_STR]; strncpy(up, args, FWZ_MAX_STR-1); 
    char *p = up; while(*p){*p=toupper((unsigned char)*p);p++;}
    
    // Named colors
    struct { const char *name; int r,g,b; } named[] = {
        {"RED",255,60,60}, {"GREEN",0,255,120}, {"BLUE",60,120,255},
        {"CYAN",0,255,255}, {"MAGENTA",255,0,200}, {"YELLOW",255,220,0},
        {"WHITE",255,255,255}, {"ORANGE",255,140,0}, {"PINK",255,100,180},
        {"PURPLE",160,0,255}, {"LIME",100,255,0}, {"NEON",0,255,150},
        {"BLACK",0,0,0}, {"GRAY",128,128,128}, {"GOLD",255,200,0},
        {NULL,0,0,0}
    };
    for(int i=0; named[i].name; i++){
        if(strcmp(up, named[i].name)==0){
            *r=named[i].r; *g=named[i].g; *b=named[i].b; return;
        }
    }
    // RANDOM
    if(strcmp(up,"RANDOM")==0){
        srand(time(NULL));
        *r=rand()%256; *g=rand()%256; *b=rand()%256; return;
    }
    // R G B numbers
    sscanf(args, "%d %d %d", r, g, b);
}

// ─────────────────────────────────────────────
//  EXPRESSION EVALUATOR (simple)
// ─────────────────────────────────────────────

static double eval_expr(FWZVars *v, const char *expr) {
    char buf[FWZ_MAX_STR]; strncpy(buf, expr, FWZ_MAX_STR-1); trim(buf);
    // Try to resolve as variable first
    const char *val = var_get(v, buf);
    if(val) return atof(val);
    // Try direct number
    return atof(buf);
}

// Simple condition evaluator: "a OP b"
static int eval_condition(FWZVars *v, const char *cond) {
    char buf[FWZ_MAX_STR]; strncpy(buf, cond, FWZ_MAX_STR-1); trim(buf);
    
    // Find operator
    const char *ops[] = {"==","!=",">=","<=",">","<", NULL};
    for(int i=0; ops[i]; i++){
        char *pos = strstr(buf, ops[i]);
        if(!pos) continue;
        
        char left[FWZ_MAX_STR]={0}, right[FWZ_MAX_STR]={0};
        int olen = strlen(ops[i]);
        strncpy(left, buf, pos-buf); trim(left);
        strncpy(right, pos+olen, FWZ_MAX_STR-1); trim(right);
        
        // Resolve vars
        const char *lv = var_get(v,left);
        if(lv) strncpy(left, lv, FWZ_MAX_STR-1);
        const char *rv = var_get(v,right);
        if(rv) strncpy(right, rv, FWZ_MAX_STR-1);
        // strip quotes
        strip_quotes(left); strip_quotes(right);
        
        // Try numeric comparison
        char *el, *er;
        double dl = strtod(left,&el), dr = strtod(right,&er);
        int numeric = (*el=='\0' && *er=='\0');
        
        if(strcmp(ops[i],"==")==0) return numeric ? dl==dr : strcmp(left,right)==0;
        if(strcmp(ops[i],"!=")==0) return numeric ? dl!=dr : strcmp(left,right)!=0;
        if(strcmp(ops[i],">=")==0) return numeric ? dl>=dr : strcmp(left,right)>=0;
        if(strcmp(ops[i],"<=")==0) return numeric ? dl<=dr : strcmp(left,right)<=0;
        if(strcmp(ops[i],">")==0)  return numeric ? dl>dr  : strcmp(left,right)>0;
        if(strcmp(ops[i],"<")==0)  return numeric ? dl<dr  : strcmp(left,right)<0;
    }
    // Boolean: "true"/"false"
    return strcmp(buf,"true")==0 || atof(buf)!=0;
}

// ─────────────────────────────────────────────
//  MAIN EXECUTOR
// ─────────────────────────────────────────────

void fwz_exec_line(FWZState *s, const char *raw_line) {
    char line[FWZ_MAX_STR];
    strncpy(line, raw_line, FWZ_MAX_STR-1);
    trim(line);
    
    // Skip empty, comments
    if(!line[0] || line[0]=='#' || (line[0]=='/' && line[1]=='/')) return;
    
    // ── VAR x = value ──
    if(starts_with_ci(line,"VAR ")) {
        char *rest = line+4; trim(rest);
        char name[FWZ_VAR_NAME]={0}, val[FWZ_MAX_STR]={0};
        char *eq = strchr(rest, '=');
        if(eq){
            strncpy(name, rest, eq-rest); trim(name);
            strncpy(val, eq+1, FWZ_MAX_STR-1); trim(val);
            strip_quotes(val);
            // check if val is a variable
            const char *v = var_get(&s->vars, val);
            var_set(&s->vars, name, v ? v : val);
        }
        return;
    }
    
    // ── LET x = expr ──
    if(starts_with_ci(line,"LET ")) {
        char *rest = line+4; trim(rest);
        char name[FWZ_VAR_NAME]={0}, expr[FWZ_MAX_STR]={0};
        char *eq = strchr(rest, '=');
        if(eq){
            strncpy(name, rest, eq-rest); trim(name);
            strncpy(expr, eq+1, FWZ_MAX_STR-1); trim(expr);
            // Interpolate vars in expr, then evaluate
            char interp[FWZ_MAX_STR]={0};
            var_interpolate(&s->vars, expr, interp, sizeof(interp));
            // Simple math eval via shell
            char shell[FWZ_MAX_STR*2];
            snprintf(shell, sizeof(shell), "printf '%%.10g' \"$(echo '%s' | bc -l 2>/dev/null)\"", interp);
            char out[64]={0};
            FILE *fp = popen(shell,"r");
            if(fp){ fread(out,1,sizeof(out)-1,fp); pclose(fp); trim(out); }
            var_set(&s->vars, name, out[0] ? out : interp);
        }
        return;
    }
    
    // ── SAY / PRINT ──
    if(starts_with_ci(line,"SAY ") || starts_with_ci(line,"PRINT ")) {
        char *rest = strchr(line,' ')+1; trim(rest);
        char out[FWZ_MAX_STR]={0};
        // check if it's a quoted string
        if(rest[0]=='"'){
            char stripped[FWZ_MAX_STR]; strncpy(stripped,rest,FWZ_MAX_STR-1);
            int len=strlen(stripped);
            if(stripped[len-1]=='"'){ stripped[len-1]='\0'; memmove(stripped,stripped+1,len-1); }
            var_interpolate(&s->vars, stripped, out, sizeof(out));
        } else {
            // variable or plain text
            const char *v = var_get(&s->vars, rest);
            if(v) strncpy(out, v, FWZ_MAX_STR-1);
            else  var_interpolate(&s->vars, rest, out, sizeof(out));
        }
        if(s->color_set) print_rgb(s->cur_r, s->cur_g, s->cur_b);
        printf("%s" RESET "\n", out);
        return;
    }
    
    // ── COLOR ──
    if(starts_with_ci(line,"COLOR ")) {
        char *rest = line+6; trim(rest);
        char up[64]; strncpy(up,rest,63); str_upper(up);
        if(strcmp(up,"CYCLE")==0){ s->color_set=0; return; } // handled separately
        s->cur_r=0; s->cur_g=255; s->cur_b=150;
        parse_color(rest, &s->cur_r, &s->cur_g, &s->cur_b);
        s->color_set=1;
        return;
    }
    
    // ── TEXT ──
    if(starts_with_ci(line,"TEXT ")) {
        char *rest = line+5; trim(rest);
        char text[FWZ_MAX_STR]={0}; int size=1;
        // extract quoted text
        if(rest[0]=='"'){
            int end=1; while(rest[end]&&rest[end]!='"') end++;
            strncpy(text,rest+1,end-1);
            rest=rest+end+1; trim(rest);
        } else {
            char tmp[FWZ_MAX_STR]; sscanf(rest,"%s",tmp);
            strncpy(text,tmp,FWZ_MAX_STR-1);
        }
        // check for SIZE N
        char *sz = strcasestr(rest,"SIZE ");
        if(sz) size=atoi(sz+5);
        int r=s->color_set?s->cur_r:0;
        int g=s->color_set?s->cur_g:255;
        int b=s->color_set?s->cur_b:150;
        fwz_print_block(text, r, g, b, size);
        return;
    }
    
    // ── ANIMATE ──
    if(starts_with_ci(line,"ANIMATE ")) {
        char *rest = line+8; trim(rest);
        char type[32]={0}, args[FWZ_MAX_STR]={0};
        sscanf(rest, "%31s %4095[^\n]", type, args);
        trim(args);
        fwz_animate(s, type, args);
        return;
    }
    
    // ── WAIT ──
    if(starts_with_ci(line,"WAIT ")) {
        float sec = atof(line+5);
        usleep((useconds_t)(sec * 1000000));
        return;
    }
    
    // ── CLEAR ──
    if(strcasecmp(line,"CLEAR")==0){
        printf("\033[2J\033[H"); return;
    }
    
    // ── INPUT "prompt" -> var ──
    if(starts_with_ci(line,"INPUT ")) {
        char *rest = line+6; trim(rest);
        char left[FWZ_MAX_STR]={0}, varname[FWZ_VAR_NAME]={0};
        char *arrow = strstr(rest,"->");
        if(arrow){
            int llen=arrow-rest;
            strncpy(left,rest,llen); trim(left);
            strncpy(varname,arrow+2,FWZ_VAR_NAME-1); trim(varname);
        } else strncpy(left,rest,FWZ_MAX_STR-1);
        // print prompt
        if(left[0]=='"'){
            char prompt[FWZ_MAX_STR]; strncpy(prompt,left+1,FWZ_MAX_STR-1);
            int len=strlen(prompt);
            if(len>0&&prompt[len-1]=='"') prompt[len-1]='\0';
            print_rgb(0,200,255); printf("%s " RESET, prompt);
        } else if(left[0]){
            print_rgb(0,200,255); printf("%s " RESET, left);
        }
        char inp[FWZ_MAX_STR]={0};
        if(fgets(inp,sizeof(inp),stdin)){ trim(inp); }
        if(varname[0]) var_set(&s->vars,varname,inp);
        return;
    }
    
    // ── IF cond THEN action ──
    if(starts_with_ci(line,"IF ")) {
        char *rest = line+3;
        char *then = strcasestr(rest," THEN ");
        if(then){
            char cond[FWZ_MAX_STR]={0}, action[FWZ_MAX_STR]={0};
            strncpy(cond,rest,then-rest); trim(cond);
            strncpy(action,then+6,FWZ_MAX_STR-1); trim(action);
            if(eval_condition(&s->vars,cond))
                fwz_exec_line(s,action);
        }
        return;
    }
    
    // ── REPEAT N TIMES action ──
    if(starts_with_ci(line,"REPEAT ")) {
        char *rest = line+7;
        int n=atoi(rest);
        char *body=strcasestr(rest," TIMES ");
        if(!body) body=strcasestr(rest," TIME ");
        if(!body){ char *sp=strchr(rest,' '); if(sp) body=sp; }
        if(body){
            body+=strspn(body," ");
            // skip "TIMES " if present
            if(starts_with_ci(body,"TIMES ")) body+=6;
            else if(starts_with_ci(body,"TIME ")) body+=5;
            for(int i=0;i<n;i++) fwz_exec_line(s,body);
        }
        return;
    }
    
    // ── FROM x TO y DO action ──
    if(starts_with_ci(line,"FROM ")) {
        int from_v=0,to_v=0;
        char action[FWZ_MAX_STR]={0};
        char *rest=line+5;
        char *to_p=strcasestr(rest," TO ");
        char *do_p=strcasestr(rest," DO ");
        if(to_p&&do_p){
            char fs[32]={0}; strncpy(fs,rest,to_p-rest); trim(fs);
            char ts[32]={0}; strncpy(ts,to_p+4,do_p-(to_p+4)); trim(ts);
            from_v=atoi(var_resolve(&s->vars,fs));
            to_v=atoi(var_resolve(&s->vars,ts));
            strncpy(action,do_p+4,FWZ_MAX_STR-1); trim(action);
            char ibuf[32];
            for(int i=from_v;i<=to_v;i++){
                snprintf(ibuf,sizeof(ibuf),"%d",i);
                var_set(&s->vars,"i",ibuf);
                fwz_exec_line(s,action);
            }
        }
        return;
    }
    
    // ── FUNC name ── (collected in first pass, skip here)
    if(starts_with_ci(line,"FUNC ")) return;
    if(strcasecmp(line,"END")==0) return;
    
    // ── CALL funcname ──
    if(starts_with_ci(line,"CALL ")) {
        char name[FWZ_VAR_NAME]={0};
        strncpy(name,line+5,FWZ_VAR_NAME-1); trim(name);
        for(int i=0;i<s->funcs.count;i++){
            if(strcmp(s->funcs.funcs[i].name,name)==0){
                for(int j=0;j<s->funcs.funcs[i].line_count;j++)
                    fwz_exec_line(s,s->funcs.funcs[i].lines[j]);
                return;
            }
        }
        print_rgb(255,60,60); printf("[fwz] Function not found: %s\n" RESET,name);
        return;
    }
    
    // ── USE modname args ──
    if(starts_with_ci(line,"USE ")) {
        char *rest=line+4; trim(rest);
        char modname[64]={0}, modargs[FWZ_MAX_STR]={0};
        sscanf(rest,"%63s %4095[^\n]",modname,modargs);
        str_lower(modname);
        
        if(strcmp(modname,"net")==0)    { fwz_mod_net(s,modargs); return; }
        if(strcmp(modname,"file")==0)   { fwz_mod_file(s,modargs); return; }
        if(strcmp(modname,"math")==0)   { fwz_mod_math(s,modargs); return; }
        if(strcmp(modname,"crypto")==0) { fwz_mod_crypto(s,modargs); return; }
        if(strcmp(modname,"sys")==0)    { fwz_mod_sys(s,modargs); return; }
        if(strcmp(modname,"str")==0)    { fwz_mod_str(s,modargs); return; }
        if(strcmp(modname,"ui")==0)     { fwz_mod_ui(s,modargs); return; }
        
        // External module
        fwz_mod_external(s, modname, modargs);
        return;
    }
    
    // ── fwz install "modname" ──
    if(starts_with_ci(line,"INSTALL ")) {
        char *rest=line+8; trim(rest);
        fwz_mod_install(s,rest);
        return;
    }
    
    // ── EXIT ──
    if(strcasecmp(line,"EXIT")==0 || strcasecmp(line,"QUIT")==0){
        exit(0);
    }
    
    // ── HELP ──
    if(strcasecmp(line,"HELP")==0){
        fwz_print_help(); return;
    }
    
    print_rgb(255,100,0);
    printf("[fwz] Unknown: %s\n" RESET, line);
}

// ─────────────────────────────────────────────
//  FILE RUNNER
// ─────────────────────────────────────────────

void fwz_run_file(FWZState *s, const char *path) {
    FILE *f = fopen(path,"r");
    if(!f){
        print_rgb(255,60,60);
        printf("[fwz] Cannot open file: %s\n" RESET,path);
        exit(1);
    }
    
    char (*all_lines)[FWZ_MAX_STR] = (char (*)[FWZ_MAX_STR])calloc(FWZ_MAX_LINES, FWZ_MAX_STR);
    if (!all_lines) { fclose(f); return; }
    int total=0;
    char buf[FWZ_MAX_STR];
    while(fgets(buf,sizeof(buf),f) && total<FWZ_MAX_LINES){
        trim(buf);
        strncpy(all_lines[total++], buf, FWZ_MAX_STR-1);
    }
    fclose(f);
    
    // First pass: collect FUNC definitions
    int i=0;
    while(i<total){
        char *ln = all_lines[i];
        if(starts_with_ci(ln,"FUNC ")){
            char fname[FWZ_VAR_NAME]={0};
            strncpy(fname,ln+5,FWZ_VAR_NAME-1); trim(fname);
            if(s->funcs.count >= FWZ_MAX_FUNCS){ i++; continue; }
            FWZFunc *fn = &s->funcs.funcs[s->funcs.count++];
            strncpy(fn->name,fname,FWZ_VAR_NAME-1);
            fn->line_count=0;
            i++;
            while(i<total){
                char *bl=all_lines[i];
                if(strcasecmp(bl,"END")==0){ i++; break; }
                if(starts_with_ci(bl,"FUNC ")){ break; }
                if(fn->line_count<FWZ_MAX_LINES)
                    strncpy(fn->lines[fn->line_count++],bl,FWZ_MAX_STR-1);
                i++;
            }
        } else i++;
    }
    
    // Second pass: execute non-FUNC lines
    int in_func=0;
    for(int j=0;j<total;j++){
        char *ln=all_lines[j];
        if(starts_with_ci(ln,"FUNC ")){ in_func=1; continue; }
        if(strcasecmp(ln,"END")==0){ in_func=0; continue; }
        if(!in_func) fwz_exec_line(s,ln);
    }
    free(all_lines);

}
// ─────────────────────────────────────────────
//  REPL
// ─────────────────────────────────────────────

void fwz_repl(FWZState *s) {
    fwz_print_banner();
    char line[FWZ_MAX_STR];
    while(1){
        print_rgb(0,200,255); printf("fwz> " RESET);
        fflush(stdout);
        if(!fgets(line,sizeof(line),stdin)) break;
        trim(line);
        if(!line[0]) continue;
        fwz_exec_line(s,line);
    }
    print_rgb(255,60,60); printf("\nGoodbye.\n" RESET);
}

// ─────────────────────────────────────────────
//  HELP & BANNER
// ─────────────────────────────────────────────

void fwz_print_banner(void) {
    print_rgb(0,255,150);
    printf(
    "███████╗██╗    ██╗███████╗\n"
    "██╔════╝██║    ██║╚══███╔╝\n"
    "█████╗  ██║ █╗ ██║  ███╔╝ \n"
    "██╔══╝  ██║███╗██║ ███╔╝  \n"
    "██║     ╚███╔███╔╝███████╗\n"
    "╚═╝      ╚══╝╚══╝ ╚══════╝\n"
    );
    printf(RESET);
    print_rgb(100,100,100);
    printf("  FWZ Lang v%s — type HELP or EXIT\n\n" RESET, FWZ_VERSION);
}

void fwz_print_help(void) {
    print_rgb(0,255,150);
    printf("── FWZ COMMANDS ─────────────────────────────\n" RESET);
    
    struct { const char *cmd; const char *desc; } cmds[] = {
        {"VAR x = val",         "переменная"},
        {"LET x = expr",        "вычисление (math)"},
        {"SAY / PRINT",         "вывод текста/переменной"},
        {"INPUT \"?\" -> var",  "ввод от пользователя"},
        {"COLOR R G B / NAME",  "установить цвет (RGB или имя)"},
        {"COLOR RANDOM",        "случайный цвет"},
        {"TEXT \"txt\" BLOCK SIZE N", "блочный ASCII текст"},
        {"ANIMATE TYPE/GLITCH/BLINK/SCROLL/RGBCYCLE/MATRIX/PROGRESS/FADEIN", "анимации"},
        {"WAIT 1.5",            "пауза в секундах"},
        {"CLEAR",               "очистить экран"},
        {"IF cond THEN action", "условие"},
        {"REPEAT N TIMES cmd",  "повторить N раз"},
        {"FROM x TO y DO cmd",  "цикл"},
        {"FUNC name / END",     "функция"},
        {"CALL name",           "вызов функции"},
        {"USE net/file/math/crypto/sys/str/ui", "встроенные модули"},
        {"INSTALL \"modname\"", "установить модуль из реестра"},
        {"USE mymod args",      "запустить внешний модуль"},
        {"EXIT",                "выход"},
        {NULL, NULL}
    };
    
    for(int i=0; cmds[i].cmd; i++){
        print_rgb(0,200,255); printf("  %-45s", cmds[i].cmd);
        print_rgb(150,150,150); printf("%s\n" RESET, cmds[i].desc);
    }
    printf("\n");
}
