#include "optix_internal.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>

static void complete_sanitize(const char *prog, char *out, size_t size) {
    size_t j = 0;
    const char *source = (prog && *prog) ? prog : "optix";

    for (size_t i = 0; source[i] && j + 1 < size; i++) {
        unsigned char c = (unsigned char)source[i];
        out[j++] = isalnum(c) ? (char)c : '_';
    }

    if (j == 0) {
        const char *fallback = "optix";
        for (size_t i = 0; fallback[i] && j + 1 < size; i++) {
            out[j++] = fallback[i];
        }
    }

    out[j] = '\0';
}

static void print_fish_quoted(const char *text) {
    putchar('\'');
    for (const char *p = text; *p; p++) {
        if (*p == '\'' || *p == '\\')
            putchar('\\');
        putchar(*p);
    }
    putchar('\'');
}

static void print_powershell_quoted(const char *text) {
    putchar('\'');
    for (const char *p = text; *p; p++) {
        if (*p == '\'')
            putchar('\'');
        putchar(*p);
    }
    putchar('\'');
}

static void print_zsh_quoted(const char *text) {
    putchar('\'');
    for (const char *p = text; *p; p++) {
        if (*p == '\'') {
            fputs("'\\''", stdout);
        } else {
            putchar(*p);
        }
    }
    putchar('\'');
}

static const char *complete_prog(const struct optix *parser) {
    return (parser && parser->prog && *parser->prog) ? parser->prog : "optix";
}

static void complete_bash(struct optix *parser, int argc, const char **argv) {
    (void)argc;
    (void)argv;
    if (!parser)
        return;

    char ident[128];
    complete_sanitize(parser->prog, ident, sizeof(ident));

    printf("# bash completion for %s\n", complete_prog(parser));
    printf("_optix_%s() {\n", ident);
    printf("    local cur=\"${COMP_WORDS[COMP_CWORD]}\"\n");
    printf("    COMPREPLY=( $(compgen -W \"");
    for (size_t i = 0; i < parser->command_count; i++) {
        if (parser->commands[i].name)
            printf("%s ", parser->commands[i].name);
    }
    for (size_t i = 0; i < parser->option_count; i++) {
        const struct optix_option *opt = &parser->options[i];
        if (opt->long_name)
            printf("--%s ", opt->long_name);
        if (opt->short_name)
            printf("-%c ", opt->short_name);
    }
    printf("\" -- \"$cur\") )\n");
    printf("}\n");
    printf("complete -F _optix_%s '", ident);
    for (const char *p = complete_prog(parser); *p; p++) {
        if (*p == '\'')
            fputs("'\\''", stdout);
        else
            putchar(*p);
    }
    printf("'\n");
}

static void complete_zsh(struct optix *parser, int argc, const char **argv) {
    (void)argc;
    (void)argv;
    if (!parser)
        return;

    char ident[128];
    complete_sanitize(parser->prog, ident, sizeof(ident));

    printf("#compdef %s\n\n", complete_prog(parser));
    printf("_optix_%s() {\n", ident);
    printf("    local -a words\n");
    printf("    words=(\n");
    for (size_t i = 0; i < parser->command_count; i++) {
        if (!parser->commands[i].name)
            continue;
        printf("        ");
        print_zsh_quoted(parser->commands[i].name);
        putchar(':');
        print_zsh_quoted(parser->commands[i].help ? parser->commands[i].help
                                                  : "");
        putchar('\n');
    }
    for (size_t i = 0; i < parser->option_count; i++) {
        const struct optix_option *opt = &parser->options[i];
        const char *help = opt->help ? opt->help : "";
        if (opt->long_name) {
            printf("        ");
            putchar('\'');
            printf("--%s", opt->long_name);
            fputs(":'", stdout);
            for (const char *p = help; *p; p++) {
                if (*p == '\'')
                    fputs("'\\''", stdout);
                else
                    putchar(*p);
            }
            fputs("'\n", stdout);
        }
        if (opt->short_name) {
            printf("        ");
            putchar('\'');
            printf("-%c", opt->short_name);
            fputs(":'", stdout);
            for (const char *p = help; *p; p++) {
                if (*p == '\'')
                    fputs("'\\''", stdout);
                else
                    putchar(*p);
            }
            fputs("'\n", stdout);
        }
    }
    printf("    )\n");
    printf("    _describe 'command' words\n");
    printf("}\n\n");
    printf("_optix_%s\n", ident);
    printf("compdef _optix_%s %s\n", ident, complete_prog(parser));
}

static void complete_fish(struct optix *parser, int argc, const char **argv) {
    (void)argc;
    (void)argv;
    if (!parser)
        return;

    const char *prog = complete_prog(parser);

    for (size_t i = 0; i < parser->command_count; i++) {
        if (!parser->commands[i].name)
            continue;
        printf("complete -c ");
        print_fish_quoted(prog);
        printf(" -a ");
        print_fish_quoted(parser->commands[i].name);
        if (parser->commands[i].help) {
            printf(" -d ");
            print_fish_quoted(parser->commands[i].help);
        }
        putchar('\n');
    }

    for (size_t i = 0; i < parser->option_count; i++) {
        const struct optix_option *opt = &parser->options[i];
        if (!opt->long_name && !opt->short_name)
            continue;

        printf("complete -c ");
        print_fish_quoted(prog);
        if (opt->long_name) {
            printf(" -l ");
            print_fish_quoted(opt->long_name);
        }
        if (opt->short_name) {
            printf(" -s %c", opt->short_name);
        }
        if (opt->help) {
            printf(" -d ");
            print_fish_quoted(opt->help);
        }
        putchar('\n');
    }
}

static void complete_powershell(struct optix *parser, int argc,
                                const char **argv) {
    (void)argc;
    (void)argv;
    if (!parser)
        return;

    printf("Register-ArgumentCompleter -Native -CommandName ");
    print_powershell_quoted(complete_prog(parser));
    printf(" -ScriptBlock {\n");
    printf("    param($wordToComplete, $commandAst, $cursorPosition)\n");
    printf("    @(\n");
    for (size_t i = 0; i < parser->command_count; i++) {
        if (!parser->commands[i].name)
            continue;
        printf("        ");
        print_powershell_quoted(parser->commands[i].name);
        putchar('\n');
    }
    for (size_t i = 0; i < parser->option_count; i++) {
        const struct optix_option *opt = &parser->options[i];
        if (opt->long_name) {
            printf("        ");
            char word[256];
            snprintf(word, sizeof(word), "--%s", opt->long_name);
            print_powershell_quoted(word);
            putchar('\n');
        }
        if (opt->short_name) {
            printf("        ");
            char word[3];
            word[0] = '-';
            word[1] = opt->short_name;
            word[2] = '\0';
            print_powershell_quoted(word);
            putchar('\n');
        }
    }
    printf("    ) | Where-Object { $_ -like \"$wordToComplete*\" } |\n");
    printf("        ForEach-Object {\n");
    printf("            "
           "[System.Management.Automation.CompletionResult]::new($_, $_, "
           "'ParameterName', $_)\n");
    printf("        }\n");
    printf("}\n");
}

void optix_complete_bash(struct optix *parser, int argc, const char **argv) {
    complete_bash(parser, argc, argv);
}

void optix_complete_zsh(struct optix *parser, int argc, const char **argv) {
    complete_zsh(parser, argc, argv);
}

void optix_complete_fish(struct optix *parser, int argc, const char **argv) {
    complete_fish(parser, argc, argv);
}

void optix_complete_powershell(struct optix *parser, int argc,
                               const char **argv) {
    complete_powershell(parser, argc, argv);
}

static char complete_match_storage[64][256];

size_t optix_complete_matches(const struct optix *parser, const char *prefix,
                              const char **out, size_t capacity) {
    if (!parser || !out || capacity == 0) {
        return 0;
    }

    const char *wanted = prefix ? prefix : "";
    if (wanted[0] == '-' && wanted[1] == '-') {
        wanted += 2;
    }

    size_t count = 0;
    for (size_t i = 0; i < parser->option_count; i++) {
        const struct optix_option *opt = &parser->options[i];
        if (!opt->long_name) {
            continue;
        }
        if (*wanted && !optix_starts_with(opt->long_name, wanted)) {
            continue;
        }
        if (count >= capacity || count >= 64) {
            break;
        }
        snprintf(complete_match_storage[count],
                 sizeof(complete_match_storage[count]), "--%s", opt->long_name);
        out[count] = complete_match_storage[count];
        count++;
    }

    return count;
}
