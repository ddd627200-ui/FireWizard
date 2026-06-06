#include "fwz.h"
#include <sys/stat.h>
#include <dirent.h>

// ─────────────────────────────────────────────
//  HELPER: run shell command and capture output
// ─────────────────────────────────────────────

static int shell_capture(const char *cmd, char *out, int outlen) {
    FILE *fp = popen(cmd, "r");
    if (!fp) return -1;
    int n = fread(out, 1, outlen-1, fp);
    out[n] = '\0';
    // trim trailing newline
    int len = strlen(out);
    while (len > 0 && (out[len-1]=='\n' || out[len-1]=='\r')) out[--len]='\0';
    pclose(fp);
    return n;
}

static void parse_arrow(const char *args, char *left, char *varname) {
    const char *arrow = strstr(args, "->");
    if (arrow) {
        int llen = arrow - args;
        strncpy(left, args, llen); left[llen] = '\0'; trim(left);
        strncpy(varname, arrow+2, FWZ_VAR_NAME-1); trim(varname);
    } else {
        strncpy(left, args, FWZ_MAX_STR-1);
        varname[0] = '\0';
    }
}

static const char *resolve(FWZState *s, const char *t) {
    static char buf[FWZ_MAX_STR];
    const char *v = var_get(&s->vars, t);
    if (v) return v;
    strncpy(buf, t, FWZ_MAX_STR-1);
    // strip quotes
    int len = strlen(buf);
    if (len>=2 && buf[0]=='"' && buf[len-1]=='"') {
        memmove(buf, buf+1, len-2); buf[len-2]='\0';
    }
    return buf;
}

// ─────────────────────────────────────────────
//  MODULE: NET
// ─────────────────────────────────────────────

void fwz_mod_net(FWZState *s, const char *args) {
    char cmd[32]={0}, rest[FWZ_MAX_STR]={0};
    sscanf(args, "%31s %4095[^\n]", cmd, rest);
    str_upper(cmd);

    char left[FWZ_MAX_STR]={0}, varname[FWZ_VAR_NAME]={0};
    parse_arrow(rest, left, varname);
    trim(left);

    char out[FWZ_MAX_STR]={0};
    char shell[FWZ_MAX_STR*2]={0};

    if (strcmp(cmd,"GET")==0) {
        // strip quotes from URL
        char url[FWZ_MAX_STR];
        strncpy(url, left, FWZ_MAX_STR-1);
        int len=strlen(url);
        if(len>=2&&url[0]=='"'&&url[len-1]=='"'){memmove(url,url+1,len-2);url[len-2]='\0';}
        snprintf(shell, sizeof(shell), "curl -s --max-time 5 \"%s\" 2>/dev/null | head -c 2000", url);
        shell_capture(shell, out, sizeof(out));
        if (varname[0]) var_set(&s->vars, varname, out);
        else { print_rgb(0,200,200); printf("%s" RESET "\n", out); }

    } else if (strcmp(cmd,"IP")==0) {
        shell_capture("curl -s --max-time 5 https://api.ipify.org 2>/dev/null", out, sizeof(out));
        if (varname[0]) var_set(&s->vars, varname, out);
        else { print_rgb(0,255,150); printf("IP: %s\n" RESET, out); }

    } else if (strcmp(cmd,"JSON")==0) {
        char url[FWZ_MAX_STR];
        strncpy(url, left, FWZ_MAX_STR-1);
        int len=strlen(url);
        if(len>=2&&url[0]=='"'&&url[len-1]=='"'){memmove(url,url+1,len-2);url[len-2]='\0';}
        snprintf(shell, sizeof(shell), "curl -s --max-time 5 \"%s\" 2>/dev/null", url);
        shell_capture(shell, out, sizeof(out));
        if (varname[0]) var_set(&s->vars, varname, out);
        else { print_rgb(0,200,200); printf("%s" RESET "\n", out); }

    } else if (strcmp(cmd,"POST")==0) {
        // POST url key=val key=val
        char url[512]={0}, data[FWZ_MAX_STR]={0};
        sscanf(left, "%511s %4095[^\n]", url, data);
        // build curl -d args
        char dargs[FWZ_MAX_STR]={0};
        char *tok = strtok(data, " ");
        while(tok){
            strncat(dargs, "-d \"", sizeof(dargs)-strlen(dargs)-1);
            strncat(dargs, tok, sizeof(dargs)-strlen(dargs)-1);
            strncat(dargs, "\" ", sizeof(dargs)-strlen(dargs)-1);
            tok = strtok(NULL," ");
        }
        snprintf(shell, sizeof(shell), "curl -s -X POST %s \"%s\" 2>/dev/null", dargs, url);
        shell_capture(shell, out, sizeof(out));
        printf("%s\n", out);

    } else if (strcmp(cmd,"DOWNLOAD")==0) {
        // DOWNLOAD url -> filename
        char url[FWZ_MAX_STR]={0};
        strncpy(url, left, FWZ_MAX_STR-1);
        int len=strlen(url);
        if(len>=2&&url[0]=='"'&&url[len-1]=='"'){memmove(url,url+1,len-2);url[len-2]='\0';}
        const char *fname = varname[0] ? varname : "download";
        snprintf(shell, sizeof(shell), "curl -s -o \"%s\" \"%s\" 2>/dev/null && echo ok", fname, url);
        shell_capture(shell, out, sizeof(out));
        print_rgb(0,255,150);
        printf("[net] Downloaded to %s\n" RESET, fname);
    } else {
        print_rgb(255,100,0);
        printf("[net] Unknown: %s\n" RESET, cmd);
    }
}

// ─────────────────────────────────────────────
//  MODULE: FILE
// ─────────────────────────────────────────────

void fwz_mod_file(FWZState *s, const char *args) {
    char cmd[32]={0}, rest[FWZ_MAX_STR]={0};
    sscanf(args, "%31s %4095[^\n]", cmd, rest);
    str_upper(cmd);

    char left[FWZ_MAX_STR]={0}, varname[FWZ_VAR_NAME]={0};
    parse_arrow(rest, left, varname);
    trim(left);

    if (strcmp(cmd,"READ")==0) {
        // strip quotes
        char path[FWZ_MAX_STR]; strncpy(path,left,FWZ_MAX_STR-1);
        int len=strlen(path);
        if(len>=2&&path[0]=='"'&&path[len-1]=='"'){memmove(path,path+1,len-2);path[len-2]='\0';}
        FILE *f = fopen(path,"r");
        if (!f) { print_rgb(255,60,60); printf("[file] Cannot open: %s\n" RESET, path); return; }
        char buf[FWZ_MAX_STR]={0};
        fread(buf, 1, sizeof(buf)-1, f); fclose(f);
        if (varname[0]) var_set(&s->vars, varname, buf);
        else { print_rgb(200,200,200); printf("%s\n" RESET, buf); }

    } else if (strcmp(cmd,"WRITE")==0) {
        // WRITE "path" content_or_var
        char path[FWZ_MAX_STR]={0}, content[FWZ_MAX_STR]={0};
        if (left[0]=='"') {
            int end=1; while(left[end]&&left[end]!='"') end++;
            strncpy(path,left+1,end-1); path[end-1]='\0';
            strncpy(content,left+end+1,FWZ_MAX_STR-1); trim(content);
        } else {
            sscanf(left,"%4095s %4095[^\n]",path,content);
        }
        const char *val = var_get(&s->vars, content);
        if (val) strncpy(content, val, FWZ_MAX_STR-1);
        // strip quotes from content
        int clen=strlen(content);
        if(clen>=2&&content[0]=='"'&&content[clen-1]=='"'){memmove(content,content+1,clen-2);content[clen-2]='\0';}
        FILE *f = fopen(path,"w");
        if (!f) { print_rgb(255,60,60); printf("[file] Cannot write: %s\n" RESET, path); return; }
        fprintf(f,"%s",content); fclose(f);
        print_rgb(0,255,150); printf("[file] Written to %s\n" RESET, path);

    } else if (strcmp(cmd,"APPEND")==0) {
        char path[FWZ_MAX_STR]={0}, content[FWZ_MAX_STR]={0};
        sscanf(left,"%4095s %4095[^\n]",path,content);
        int plen=strlen(path);
        if(plen>=2&&path[0]=='"'&&path[plen-1]=='"'){memmove(path,path+1,plen-2);path[plen-2]='\0';}
        const char *val = var_get(&s->vars, content);
        if (val) strncpy(content, val, FWZ_MAX_STR-1);
        int clen=strlen(content);
        if(clen>=2&&content[0]=='"'&&content[clen-1]=='"'){memmove(content,content+1,clen-2);content[clen-2]='\0';}
        FILE *f = fopen(path,"a");
        if (!f) return;
        fprintf(f,"%s\n",content); fclose(f);

    } else if (strcmp(cmd,"LIST")==0) {
        char path[FWZ_MAX_STR]={0};
        strncpy(path, left[0]?left:".", FWZ_MAX_STR-1);
        int len=strlen(path);
        if(len>=2&&path[0]=='"'&&path[len-1]=='"'){memmove(path,path+1,len-2);path[len-2]='\0';}
        DIR *d = opendir(path);
        if (!d) { print_rgb(255,60,60); printf("[file] Cannot list: %s\n" RESET, path); return; }
        struct dirent *ent;
        while ((ent=readdir(d))) {
            if (ent->d_name[0]=='.') continue;
            print_rgb(0,200,255);
            printf("  %s %s\n" RESET,
                ent->d_type==DT_DIR?"[DIR] ":"[FILE]", ent->d_name);
        }
        closedir(d);

    } else if (strcmp(cmd,"DELETE")==0) {
        char path[FWZ_MAX_STR]; strncpy(path,left,FWZ_MAX_STR-1);
        int len=strlen(path);
        if(len>=2&&path[0]=='"'&&path[len-1]=='"'){memmove(path,path+1,len-2);path[len-2]='\0';}
        if (remove(path)==0) { print_rgb(0,255,150); printf("[file] Deleted %s\n" RESET, path); }
        else { print_rgb(255,60,60); printf("[file] Delete failed: %s\n" RESET, path); }

    } else if (strcmp(cmd,"EXISTS")==0) {
        char path[FWZ_MAX_STR]; strncpy(path,left,FWZ_MAX_STR-1);
        int len=strlen(path);
        if(len>=2&&path[0]=='"'&&path[len-1]=='"'){memmove(path,path+1,len-2);path[len-2]='\0';}
        struct stat st;
        const char *result = stat(path,&st)==0 ? "true" : "false";
        if (varname[0]) var_set(&s->vars,varname,result);
        else printf("%s\n",result);

    } else if (strcmp(cmd,"MKDIR")==0) {
        char path[FWZ_MAX_STR]; strncpy(path,left,FWZ_MAX_STR-1);
        int len=strlen(path);
        if(len>=2&&path[0]=='"'&&path[len-1]=='"'){memmove(path,path+1,len-2);path[len-2]='\0';}
        mkdir(path, 0755);
        print_rgb(0,255,150); printf("[file] Created dir: %s\n" RESET, path);
    } else {
        print_rgb(255,100,0); printf("[file] Unknown: %s\n" RESET, cmd);
    }
}

// ─────────────────────────────────────────────
//  MODULE: MATH
// ─────────────────────────────────────────────

void fwz_mod_math(FWZState *s, const char *args) {
    char cmd[32]={0}, rest[FWZ_MAX_STR]={0};
    sscanf(args, "%31s %4095[^\n]", cmd, rest);
    str_upper(cmd);

    char left[FWZ_MAX_STR]={0}, varname[FWZ_VAR_NAME]={0};
    parse_arrow(rest, left, varname);
    trim(left);

    char a_str[64]={0}, b_str[64]={0};
    sscanf(left, "%63s %63s", a_str, b_str);
    double a = atof(var_resolve(&s->vars, a_str));
    double b = b_str[0] ? atof(var_resolve(&s->vars, b_str)) : 0;
    double result = 0;
    int has_result = 1;

    if      (strcmp(cmd,"SQRT")==0)   result = sqrt(a);
    else if (strcmp(cmd,"POW")==0)    result = pow(a,b);
    else if (strcmp(cmd,"ABS")==0)    result = fabs(a);
    else if (strcmp(cmd,"FLOOR")==0)  result = floor(a);
    else if (strcmp(cmd,"CEIL")==0)   result = ceil(a);
    else if (strcmp(cmd,"ROUND")==0)  result = round(a);
    else if (strcmp(cmd,"SIN")==0)    result = sin(a);
    else if (strcmp(cmd,"COS")==0)    result = cos(a);
    else if (strcmp(cmd,"LOG")==0)    result = log(a);
    else if (strcmp(cmd,"PI")==0)     result = M_PI;
    else if (strcmp(cmd,"E")==0)      result = M_E;
    else if (strcmp(cmd,"MAX")==0)    result = a > b ? a : b;
    else if (strcmp(cmd,"MIN")==0)    result = a < b ? a : b;
    else if (strcmp(cmd,"MOD")==0)    result = fmod(a,b);
    else if (strcmp(cmd,"RANDOM")==0) {
        srand(time(NULL));
        int lo=(int)a, hi=(int)b;
        if(hi<=lo) hi=lo+100;
        result = lo + rand()%(hi-lo+1);
    }
    else { has_result=0; print_rgb(255,100,0); printf("[math] Unknown: %s\n" RESET,cmd); }

    if (has_result) {
        char buf[64];
        // integer if no fraction
        if (result == (long long)result)
            snprintf(buf, sizeof(buf), "%lld", (long long)result);
        else
            snprintf(buf, sizeof(buf), "%.6g", result);
        if (varname[0]) var_set(&s->vars, varname, buf);
        else { print_rgb(0,200,255); printf("[math] = %s\n" RESET, buf); }
    }
}

// ─────────────────────────────────────────────
//  MODULE: CRYPTO
// ─────────────────────────────────────────────

// Simple MD5 implementation
static void md5_hex(const char *input, char *out);
static void sha256_hex(const char *input, char *out);
static void base64_encode(const char *in, int inlen, char *out);
static void base64_decode(const char *in, char *out);

void fwz_mod_crypto(FWZState *s, const char *args) {
    char cmd[32]={0}, rest[FWZ_MAX_STR]={0};
    sscanf(args, "%31s %4095[^\n]", cmd, rest);
    str_upper(cmd);

    char left[FWZ_MAX_STR]={0}, varname[FWZ_VAR_NAME]={0};
    parse_arrow(rest, left, varname);
    trim(left);

    char result[FWZ_MAX_STR]={0};
    char shell[FWZ_MAX_STR*2]={0};
    int has_result=0;

    if (strcmp(cmd,"MD5")==0) {
        const char *text = resolve(s,left);
        // Use system md5sum if available
        snprintf(shell,sizeof(shell),"printf '%%s' '%s' | md5sum 2>/dev/null | cut -d' ' -f1",text);
        if(shell_capture(shell,result,sizeof(result))<=0) {
            // fallback: openssl
            snprintf(shell,sizeof(shell),"printf '%%s' '%s' | openssl md5 2>/dev/null | awk '{print $2}'",text);
            shell_capture(shell,result,sizeof(result));
        }
        has_result=1;

    } else if (strcmp(cmd,"SHA256")==0) {
        const char *text = resolve(s,left);
        snprintf(shell,sizeof(shell),"printf '%%s' '%s' | sha256sum 2>/dev/null | cut -d' ' -f1",text);
        if(shell_capture(shell,result,sizeof(result))<=0){
            snprintf(shell,sizeof(shell),"printf '%%s' '%s' | openssl sha256 2>/dev/null | awk '{print $2}'",text);
            shell_capture(shell,result,sizeof(result));
        }
        has_result=1;

    } else if (strcmp(cmd,"SHA512")==0) {
        const char *text = resolve(s,left);
        snprintf(shell,sizeof(shell),"printf '%%s' '%s' | sha512sum 2>/dev/null | cut -d' ' -f1",text);
        shell_capture(shell,result,sizeof(result));
        has_result=1;

    } else if (strcmp(cmd,"BASE64")==0) {
        // BASE64 ENCODE/DECODE text
        char sub[16]={0}, text[FWZ_MAX_STR]={0};
        sscanf(left,"%15s %4095[^\n]",sub,text);
        str_upper(sub);
        const char *val = resolve(s,text);
        if(strcmp(sub,"ENCODE")==0)
            snprintf(shell,sizeof(shell),"printf '%%s' '%s' | base64 2>/dev/null",val);
        else
            snprintf(shell,sizeof(shell),"printf '%%s' '%s' | base64 -d 2>/dev/null",val);
        shell_capture(shell,result,sizeof(result));
        has_result=1;

    } else if (strcmp(cmd,"UUID")==0) {
        // Generate UUID
        snprintf(shell,sizeof(shell),"cat /proc/sys/kernel/random/uuid 2>/dev/null || uuidgen 2>/dev/null");
        if(shell_capture(shell,result,sizeof(result))<=0){
            // manual UUID
            srand(time(NULL));
            snprintf(result,sizeof(result),
                "%08x-%04x-4%03x-%04x-%012x",
                rand()&0xffffffff, rand()&0xffff,
                rand()&0x0fff, (rand()&0x3fff)|0x8000,
                rand()&0xffffffffffff);
        }
        has_result=1;

    } else if (strcmp(cmd,"PASSWORD")==0) {
        int len = left[0] ? atoi(resolve(s,left)) : 16;
        if(len<4) len=16; if(len>128) len=128;
        const char *chars="abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789!@#$%^&*";
        int clen=strlen(chars);
        srand(time(NULL));
        for(int i=0;i<len;i++) result[i]=chars[rand()%clen];
        result[len]='\0';
        has_result=1;

    } else if (strcmp(cmd,"TOKEN")==0) {
        int bytes = left[0] ? atoi(resolve(s,left))/2 : 16;
        snprintf(shell,sizeof(shell),"head -c %d /dev/urandom | xxd -p | tr -d '\\n' | head -c %d",bytes,bytes*2);
        shell_capture(shell,result,sizeof(result));
        has_result=1;

    } else {
        print_rgb(255,100,0); printf("[crypto] Unknown: %s\n" RESET,cmd);
    }

    if(has_result){
        if(varname[0]) var_set(&s->vars,varname,result);
        else { print_rgb(0,255,150); printf("[crypto] = %s\n" RESET,result); }
    }
}

// ─────────────────────────────────────────────
//  MODULE: SYS
// ─────────────────────────────────────────────

void fwz_mod_sys(FWZState *s, const char *args) {
    char cmd[32]={0}, rest[FWZ_MAX_STR]={0};
    sscanf(args, "%31s %4095[^\n]", cmd, rest);
    str_upper(cmd);

    char left[FWZ_MAX_STR]={0}, varname[FWZ_VAR_NAME]={0};
    parse_arrow(rest, left, varname);
    trim(left);

    char out[FWZ_MAX_STR]={0};
    char shell[FWZ_MAX_STR*2]={0};

    if (strcmp(cmd,"RUN")==0) {
        // strip quotes
        char cmd2[FWZ_MAX_STR]; strncpy(cmd2,left,FWZ_MAX_STR-1);
        int len=strlen(cmd2);
        if(len>=2&&cmd2[0]=='"'&&cmd2[len-1]=='"'){memmove(cmd2,cmd2+1,len-2);cmd2[len-2]='\0';}
        shell_capture(cmd2, out, sizeof(out));
        if(varname[0]) var_set(&s->vars,varname,out);
        else { print_rgb(200,200,200); printf("%s\n" RESET,out); }

    } else if (strcmp(cmd,"TIME")==0) {
        time_t t=time(NULL); struct tm *tm=localtime(&t);
        char buf[32]; strftime(buf,sizeof(buf),"%H:%M:%S",tm);
        if(varname[0]) var_set(&s->vars,varname,buf);
        else { print_rgb(0,200,255); printf("%s\n" RESET,buf); }

    } else if (strcmp(cmd,"DATE")==0) {
        time_t t=time(NULL); struct tm *tm=localtime(&t);
        char buf[32]; strftime(buf,sizeof(buf),"%Y-%m-%d",tm);
        if(varname[0]) var_set(&s->vars,varname,buf);
        else { print_rgb(0,200,255); printf("%s\n" RESET,buf); }

    } else if (strcmp(cmd,"OS")==0) {
        shell_capture("uname -sr", out, sizeof(out));
        if(varname[0]) var_set(&s->vars,varname,out);
        else { print_rgb(0,200,255); printf("%s\n" RESET,out); }

    } else if (strcmp(cmd,"CWD")==0) {
        char cwd[512]; getcwd(cwd,sizeof(cwd));
        if(varname[0]) var_set(&s->vars,varname,cwd);
        else { print_rgb(0,200,255); printf("%s\n" RESET,cwd); }

    } else if (strcmp(cmd,"ENV")==0) {
        char key[FWZ_VAR_NAME]; strncpy(key,left,FWZ_VAR_NAME-1);
        const char *val = getenv(key);
        if(varname[0]) var_set(&s->vars,varname,val?val:"");
        else printf("%s\n",val?val:"");

    } else if (strcmp(cmd,"SLEEP")==0) {
        float sec = atof(left);
        usleep((useconds_t)(sec*1000000));

    } else if (strcmp(cmd,"MKDIR")==0) {
        char path[FWZ_MAX_STR]; strncpy(path,left,FWZ_MAX_STR-1);
        int len=strlen(path);
        if(len>=2&&path[0]=='"'&&path[len-1]=='"'){memmove(path,path+1,len-2);path[len-2]='\0';}
        snprintf(shell,sizeof(shell),"mkdir -p \"%s\"",path);
        system(shell);
        print_rgb(0,255,150); printf("[sys] Created: %s\n" RESET,path);

    } else if (strcmp(cmd,"ARCH")==0) {
        shell_capture("uname -m", out, sizeof(out));
        if(varname[0]) var_set(&s->vars,varname,out);
        else printf("%s\n",out);

    } else if (strcmp(cmd,"MEM")==0) {
        shell_capture("free -h 2>/dev/null | awk '/^Mem:/{print $2\" total, \"$3\" used\"}'",out,sizeof(out));
        if(varname[0]) var_set(&s->vars,varname,out);
        else printf("%s\n",out);

    } else {
        print_rgb(255,100,0); printf("[sys] Unknown: %s\n" RESET,cmd);
    }
}

// ─────────────────────────────────────────────
//  MODULE: STR
// ─────────────────────────────────────────────

void fwz_mod_str(FWZState *s, const char *args) {
    char cmd[32]={0}, rest[FWZ_MAX_STR]={0};
    sscanf(args, "%31s %4095[^\n]", cmd, rest);
    str_upper(cmd);

    char left[FWZ_MAX_STR]={0}, varname[FWZ_VAR_NAME]={0};
    parse_arrow(rest, left, varname);
    trim(left);

    char result[FWZ_MAX_STR]={0};
    int has_result=0;

    // Parse first and second token from left
    char tok1[FWZ_MAX_STR]={0}, tok2[FWZ_MAX_STR]={0}, tok3[FWZ_MAX_STR]={0};
    // Handle quoted first argument
    if(left[0]=='"'){
        int end=1; while(left[end]&&left[end]!='"') end++;
        strncpy(tok1,left,end+1); tok1[end+1]='\0';
        sscanf(left+end+1,"%4095s %4095[^\n]",tok2,tok3);
    } else {
        sscanf(left,"%4095s %4095s %4095[^\n]",tok1,tok2,tok3);
    }
    const char *v1 = resolve(s,tok1);

    if(strcmp(cmd,"UPPER")==0){
        strncpy(result,v1,FWZ_MAX_STR-1); str_upper(result); has_result=1;
    } else if(strcmp(cmd,"LOWER")==0){
        strncpy(result,v1,FWZ_MAX_STR-1); str_lower(result); has_result=1;
    } else if(strcmp(cmd,"LEN")==0){
        snprintf(result,sizeof(result),"%zu",strlen(v1)); has_result=1;
    } else if(strcmp(cmd,"REVERSE")==0){
        int len=strlen(v1); strncpy(result,v1,FWZ_MAX_STR-1);
        for(int i=0,j=len-1;i<j;i++,j--){char tmp=result[i];result[i]=result[j];result[j]=tmp;}
        has_result=1;
    } else if(strcmp(cmd,"TRIM")==0){
        strncpy(result,v1,FWZ_MAX_STR-1); trim(result); has_result=1;
    } else if(strcmp(cmd,"CONTAINS")==0){
        const char *v2=resolve(s,tok2);
        strncpy(result,strstr(v1,v2)?"true":"false",sizeof(result)-1); has_result=1;
    } else if(strcmp(cmd,"REPLACE")==0){
        const char *old=resolve(s,tok2); const char *nw=resolve(s,tok3);
        strncpy(result,v1,FWZ_MAX_STR-1);
        char *pos=strstr(result,old);
        if(pos){
            char tmp[FWZ_MAX_STR]={0};
            int before=pos-result;
            strncpy(tmp,result,before);
            strncat(tmp,nw,FWZ_MAX_STR-strlen(tmp)-1);
            strncat(tmp,pos+strlen(old),FWZ_MAX_STR-strlen(tmp)-1);
            strncpy(result,tmp,FWZ_MAX_STR-1);
        }
        has_result=1;
    } else if(strcmp(cmd,"SLICE")==0){
        int a=atoi(tok2); int b=tok3[0]?atoi(tok3):(int)strlen(v1);
        int len=strlen(v1);
        if(a<0)a=0; if(b>len)b=len; if(a>b)a=b;
        strncpy(result,v1+a,b-a); result[b-a]='\0'; has_result=1;
    } else if(strcmp(cmd,"COUNT")==0){
        const char *v2=resolve(s,tok2); int vlen2=strlen(v2); int cnt=0;
        const char *p=v1;
        while((p=strstr(p,v2))){cnt++;p+=vlen2>0?vlen2:1;}
        snprintf(result,sizeof(result),"%d",cnt); has_result=1;
    } else if(strcmp(cmd,"STARTSWITH")==0){
        const char *v2=resolve(s,tok2);
        strncpy(result,strncmp(v1,v2,strlen(v2))==0?"true":"false",sizeof(result)-1); has_result=1;
    } else if(strcmp(cmd,"ENDSWITH")==0){
        const char *v2=resolve(s,tok2); int l1=strlen(v1),l2=strlen(v2);
        strncpy(result,(l1>=l2&&strcmp(v1+l1-l2,v2)==0)?"true":"false",sizeof(result)-1); has_result=1;
    } else {
        print_rgb(255,100,0); printf("[str] Unknown: %s\n" RESET,cmd);
    }

    if(has_result){
        if(varname[0]) var_set(&s->vars,varname,result);
        else { print_rgb(0,200,200); printf("[str] = %s\n" RESET,result); }
    }
}

// ─────────────────────────────────────────────
//  MODULE: UI
// ─────────────────────────────────────────────

static void ui_border_line(int w, const char *l, const char *m, const char *r_s) {
    print_rgb(0,200,200);
    printf("%s",l);
    for(int i=0;i<w;i++) printf("─");
    printf("%s" RESET "\n",r_s);
}

void fwz_mod_ui(FWZState *s, const char *args) {
    char cmd[32]={0}, rest[FWZ_MAX_STR]={0};
    sscanf(args, "%31s %4095[^\n]", cmd, rest);
    str_upper(cmd);
    trim(rest);

    if(strcmp(cmd,"BANNER")==0){
        // Strip quotes
        char text[FWZ_MAX_STR]; strncpy(text,rest,FWZ_MAX_STR-1);
        int len=strlen(text);
        if(len>=2&&text[0]=='"'&&text[len-1]=='"'){memmove(text,text+1,len-2);text[len-2]='\0';}
        const char *v=var_get(&s->vars,text); if(v) strncpy(text,v,FWZ_MAX_STR-1);
        int w=strlen(text)+4; if(w<30)w=30;
        print_rgb(0,200,200); printf("╔"); for(int i=0;i<w;i++) printf("═"); printf("╗\n");
        print_rgb(0,200,200); printf("║");
        print_rgb(0,255,150);
        // center text
        int pad=(w-strlen(text))/2;
        for(int i=0;i<pad;i++) printf(" ");
        printf("%s",text);
        for(int i=0;i<w-(int)strlen(text)-pad;i++) printf(" ");
        print_rgb(0,200,200); printf("║\n");
        print_rgb(0,200,200); printf("╚"); for(int i=0;i<w;i++) printf("═"); printf("╝\n" RESET);

    } else if(strcmp(cmd,"SEPARATOR")==0){
        char text[FWZ_MAX_STR]={0}; strncpy(text,rest,FWZ_MAX_STR-1);
        int len=strlen(text);
        if(len>=2&&text[0]=='"'&&text[len-1]=='"'){memmove(text,text+1,len-2);text[len-2]='\0';}
        const char *v=var_get(&s->vars,text); if(v) strncpy(text,v,FWZ_MAX_STR-1);
        int tlen=strlen(text);
        print_rgb(0,200,200);
        if(tlen>0){
            int pad=(40-tlen-2)/2; if(pad<1)pad=1;
            for(int i=0;i<pad;i++) printf("─");
            print_rgb(255,200,0); printf(" %s ",text);
            print_rgb(0,200,200);
            for(int i=0;i<pad;i++) printf("─");
        } else {
            for(int i=0;i<40;i++) printf("─");
        }
        printf(RESET "\n");

    } else if(strcmp(cmd,"TITLE")==0){
        char text[FWZ_MAX_STR]; strncpy(text,rest,FWZ_MAX_STR-1);
        int len=strlen(text);
        if(len>=2&&text[0]=='"'&&text[len-1]=='"'){memmove(text,text+1,len-2);text[len-2]='\0';}
        const char *v=var_get(&s->vars,text); if(v) strncpy(text,v,FWZ_MAX_STR-1);
        str_upper(text);
        printf("\n"); print_rgb(0,255,150); printf("  ▶ %s\n\n" RESET,text);

    } else if(strcmp(cmd,"MENU")==0){
        // MENU "opt1,opt2,opt3" -> var
        char left[FWZ_MAX_STR]={0}, varname[FWZ_VAR_NAME]={0};
        parse_arrow(rest, left, varname);
        trim(left);
        char opts_str[FWZ_MAX_STR]={0}; strncpy(opts_str,left,FWZ_MAX_STR-1);
        int len=strlen(opts_str);
        if(len>=2&&opts_str[0]=='"'&&opts_str[len-1]=='"'){memmove(opts_str,opts_str+1,len-2);opts_str[len-2]='\0';}
        const char *v=var_get(&s->vars,opts_str); if(v) strncpy(opts_str,v,FWZ_MAX_STR-1);
        // split by comma
        char *opts[64]; int nopt=0;
        char *tok=strtok(opts_str,",");
        while(tok&&nopt<64){ opts[nopt++]=tok; tok=strtok(NULL,","); }
        print_rgb(0,200,200); printf("\n  ┌─ MENU ─────────────────┐\n");
        for(int i=0;i<nopt;i++){
            print_rgb(0,200,200); printf("  │ ");
            print_rgb(255,200,0); printf("[%d]",i+1);
            print_rgb(200,200,200); printf(" %-22s",opts[i]);
            print_rgb(0,200,200); printf("│\n");
        }
        print_rgb(0,200,200); printf("  └────────────────────────┘\n" RESET);
        print_rgb(0,200,255); printf("  Select> " RESET);
        char choice[16]={0};
        if(!fgets(choice,sizeof(choice),stdin)) return;
        trim(choice);
        int idx=atoi(choice)-1;
        if(idx>=0&&idx<nopt){
            if(varname[0]) var_set(&s->vars,varname,opts[idx]);
            else { print_rgb(0,255,150); printf("Selected: %s\n" RESET,opts[idx]); }
        } else {
            print_rgb(255,60,60); printf("[ui] Invalid choice\n" RESET);
        }

    } else if(strcmp(cmd,"BOX")==0){
        // BOX "title" "content"
        char title[FWZ_MAX_STR]={0}, content[FWZ_MAX_STR]={0};
        char *p=rest;
        if(*p=='"'){
            p++; char *end=strchr(p,'"');
            if(end){ strncpy(title,p,end-p); p=end+1; trim(p); }
        }
        if(*p=='"'){
            p++; char *end=strrchr(p,'"');
            if(end) strncpy(content,p,end-p);
        }
        int w=40;
        print_rgb(0,200,200);
        printf("┌─ "); print_rgb(0,255,150); printf("%s",title);
        print_rgb(0,200,200);
        int tlen=strlen(title);
        for(int i=0;i<w-tlen-2;i++) printf("─");
        printf("┐\n");
        // content lines
        char *line=strtok(content,"\\n");
        while(line){
            print_rgb(0,200,200); printf("│ ");
            print_rgb(200,200,200); printf("%-*s",w,line);
            print_rgb(0,200,200); printf("│\n");
            line=strtok(NULL,"\\n");
        }
        print_rgb(0,200,200);
        printf("└"); for(int i=0;i<w+2;i++) printf("─"); printf("┘\n" RESET);

    } else if(strcmp(cmd,"CONFIRM")==0){
        char left[FWZ_MAX_STR]={0}, varname[FWZ_VAR_NAME]={0};
        parse_arrow(rest, left, varname);
        int len=strlen(left);
        if(len>=2&&left[0]=='"'&&left[len-1]=='"'){memmove(left,left+1,len-2);left[len-2]='\0';}
        print_rgb(255,200,0); printf("  %s [y/n]: " RESET,left);
        char ans[8]={0};
        if(!fgets(ans,sizeof(ans),stdin)) return;
        trim(ans);
        const char *result=(ans[0]=='y'||ans[0]=='Y')?"true":"false";
        if(varname[0]) var_set(&s->vars,varname,result);
        else printf("%s\n",result);

    } else if(strcmp(cmd,"TABLE")==0){
        // TABLE "Col1,Col2" "r1c1,r1c2|r2c1,r2c2"
        char hdr_str[FWZ_MAX_STR]={0}, rows_str[FWZ_MAX_STR]={0};
        char *p=rest;
        if(*p=='"'){ p++; char *e=strchr(p,'"'); if(e){strncpy(hdr_str,p,e-p);p=e+1;trim(p);} }
        if(*p=='"'){ p++; char *e=strrchr(p,'"'); if(e) strncpy(rows_str,p,e-p); }
        // headers
        char *hdrs[16]; int nh=0;
        char *tok=strtok(hdr_str,",");
        while(tok&&nh<16){hdrs[nh++]=tok;tok=strtok(NULL,",");}
        // col widths
        int cw[16]={0};
        for(int i=0;i<nh;i++) cw[i]=strlen(hdrs[i]);
        // rows
        char *rowptrs[64]; int nr=0;
        tok=strtok(rows_str,"|");
        while(tok&&nr<64){rowptrs[nr++]=tok;tok=strtok(NULL,"|");}
        // top border
        print_rgb(0,200,200); printf("┌");
        for(int i=0;i<nh;i++){printf("─────────");if(i<nh-1)printf("┬");}
        printf("┐\n");
        // headers
        printf("│");
        for(int i=0;i<nh;i++){
            print_rgb(0,255,150); printf(" %-7s ",hdrs[i]);
            print_rgb(0,200,200); printf("│");
        }
        printf("\n");
        // sep
        printf("├");
        for(int i=0;i<nh;i++){printf("─────────");if(i<nh-1)printf("┼");}
        printf("┤\n");
        // rows
        for(int r=0;r<nr;r++){
            char cells[16][64]={0}; int nc=0;
            char *ct=strtok(rowptrs[r],",");
            while(ct&&nc<16){strncpy(cells[nc++],ct,63);ct=strtok(NULL,",");}
            printf("│");
            for(int i=0;i<nh;i++){
                print_rgb(200,200,200); printf(" %-7s ",i<nc?cells[i]:"");
                print_rgb(0,200,200); printf("│");
            }
            printf("\n");
        }
        // bottom
        printf("└");
        for(int i=0;i<nh;i++){printf("─────────");if(i<nh-1)printf("┴");}
        printf("┘\n" RESET);

    } else if(strcmp(cmd,"PROGRESS")==0){
        char text[FWZ_MAX_STR]; strncpy(text,rest,FWZ_MAX_STR-1);
        int len=strlen(text);
        if(len>=2&&text[0]=='"'&&text[len-1]=='"'){memmove(text,text+1,len-2);text[len-2]='\0';}
        int r=s->color_set?s->cur_r:0;
        int g=s->color_set?s->cur_g:200;
        int b=s->color_set?s->cur_b:255;
        fwz_anim_progress(text,r,g,b);

    } else if(strcmp(cmd,"CLEAR")==0){
        printf("\033[2J\033[H");

    } else {
        print_rgb(255,100,0); printf("[ui] Unknown: %s\n" RESET,cmd);
    }
}

// ─────────────────────────────────────────────
//  MODULE INSTALLER
// ─────────────────────────────────────────────

void fwz_mod_install(FWZState *s, const char *modname) {
    char name[FWZ_VAR_NAME]={0};
    strncpy(name, modname, FWZ_VAR_NAME-1);
    // strip quotes
    int len=strlen(name);
    if(len>=2&&name[0]=='"'&&name[len-1]=='"'){memmove(name,name+1,len-2);name[len-2]='\0';}
    trim(name);

    char moddir[512];
    snprintf(moddir, sizeof(moddir), "%s/.fwz/modules", s->home);

    // Create dir if not exists
    char mk[600]; snprintf(mk,sizeof(mk),"mkdir -p \"%s\"",moddir); system(mk);

    char dest[600];
    snprintf(dest, sizeof(dest), "%s/%s.fwz", moddir, name);

    print_rgb(0,200,255);
    printf("[fwz] Installing module: %s\n" RESET, name);

    // Try download from registry (GitHub raw)
    char url[512];
    snprintf(url, sizeof(url),
        "https://raw.githubusercontent.com/frozx/fwz-modules/main/%s.fwz", name);

    char shell[FWZ_MAX_STR*2];
    snprintf(shell, sizeof(shell),
        "curl -sf --max-time 10 -o \"%s\" \"%s\" 2>/dev/null && echo OK || echo FAIL",
        dest, url);

    char out[32]={0};
    shell_capture(shell, out, sizeof(out));

    if(strncmp(out,"OK",2)==0){
        print_rgb(0,255,150);
        printf("[fwz] Module '%s' installed to %s\n" RESET, name, dest);
    } else {
        print_rgb(255,60,60);
        printf("[fwz] Module '%s' not found in registry.\n", name);
        printf("      Place your .fwz file manually in: %s/\n" RESET, moddir);
    }
}

// ─────────────────────────────────────────────
//  EXTERNAL MODULE RUNNER
// ─────────────────────────────────────────────

void fwz_mod_external(FWZState *s, const char *modname, const char *args) {
    char path[600];
    snprintf(path, sizeof(path), "%s/.fwz/modules/%s.fwz", s->home, modname);

    FILE *f = fopen(path, "r");
    if (!f) {
        print_rgb(255,60,60);
        printf("[fwz] Module '%s' not found.\n", modname);
        printf("      Run: fwz install \"%s\"\n" RESET, modname);
        return;
    }
    fclose(f);

    // Set args as variable and run the module file
    if (args && args[0])
        var_set(&s->vars, "MOD_ARGS", args);

    fwz_run_file(s, path);
}
