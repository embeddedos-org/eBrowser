// SPDX-License-Identifier: MIT
#include "eBrowser/css_parser.h"
#include "eBrowser/compat.h"
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdio.h>

void eb_css_init_stylesheet(eb_stylesheet_t *ss) {
    if (!ss) return;
    memset(ss, 0, sizeof(eb_stylesheet_t));
}

static void trim(char *s) {
    if (!s) return;
    char *start = s;
    while (*start && isspace((unsigned char)*start)) start++;
    if (start != s) memmove(s, start, strlen(start) + 1);
    size_t len = strlen(s);
    while (len > 0 && isspace((unsigned char)s[len - 1])) s[--len] = '\0';
}

/* Parses one CSS color value into *out. Returns false, and leaves *out
 * unchanged, when str is not a color this parser understands. */
static bool parse_color_value(const char *str, eb_color_t *out) {
    eb_color_t c = {0, 0, 0, 255};
    if (!str) return false;
    while (isspace((unsigned char)*str)) str++;
    if (*str == '#') {
        str++;
        unsigned int hex = 0;
        size_t len = 0;
        const char *p = str;
        while (isxdigit((unsigned char)*p)) { p++; len++; }
        if (len != 6 && len != 3) return false;
        sscanf(str, "%x", &hex);
        if (len == 6) { c.r = (uint8_t)((hex >> 16) & 0xFF); c.g = (uint8_t)((hex >> 8) & 0xFF); c.b = (uint8_t)(hex & 0xFF); }
        else { c.r = (uint8_t)(((hex >> 8) & 0xF) * 17); c.g = (uint8_t)(((hex >> 4) & 0xF) * 17); c.b = (uint8_t)((hex & 0xF) * 17); }
        *out = c;
        return true;
    }
    if (strncasecmp(str, "rgb(", 4) == 0) {
        int r, g, b;
        if (sscanf(str, "rgb(%d,%d,%d)", &r, &g, &b) == 3 || sscanf(str, "rgb( %d , %d , %d )", &r, &g, &b) == 3) {
            c.r = (uint8_t)(r < 0 ? 0 : r > 255 ? 255 : r); c.g = (uint8_t)(g < 0 ? 0 : g > 255 ? 255 : g); c.b = (uint8_t)(b < 0 ? 0 : b > 255 ? 255 : b);
            *out = c;
            return true;
        }
        return false;
    }
    static const struct { const char *name; uint8_t r, g, b; } named[] = {
        {"black",0,0,0},{"white",255,255,255},{"red",255,0,0},{"green",0,128,0},{"blue",0,0,255},{"yellow",255,255,0},
        {"gray",128,128,128},{"grey",128,128,128},{"silver",192,192,192},{"orange",255,165,0},{"purple",128,0,128},
        {"navy",0,0,128},{"teal",0,128,128},{"maroon",128,0,0},{"aqua",0,255,255},{"lime",0,255,0},{"transparent",0,0,0},
        {"aliceblue",240,248,255}, {"antiquewhite",250,235,215}, {"aquamarine",127,255,212}, {"azure",240,255,255},
        {"beige",245,245,220}, {"bisque",255,228,196}, {"blanchedalmond",255,235,205}, {"blueviolet",138,43,226},
        {"brown",165,42,42}, {"burlywood",222,184,135}, {"cadetblue",95,158,160}, {"chartreuse",127,255,0},
        {"chocolate",210,105,30}, {"coral",255,127,80}, {"cornflowerblue",100,149,237}, {"cornsilk",255,248,220},
        {"crimson",220,20,60}, {"cyan",0,255,255}, {"darkblue",0,0,139}, {"darkcyan",0,139,139}, {"darkgoldenrod",184,134,11},
        {"darkgray",169,169,169}, {"darkgreen",0,100,0}, {"darkgrey",169,169,169}, {"darkkhaki",189,183,107},
        {"darkmagenta",139,0,139}, {"darkolivegreen",85,107,47}, {"darkorange",255,140,0}, {"darkorchid",153,50,204},
        {"darkred",139,0,0}, {"darksalmon",233,150,122}, {"darkseagreen",143,188,143}, {"darkslateblue",72,61,139},
        {"darkslategray",47,79,79}, {"darkslategrey",47,79,79}, {"darkturquoise",0,206,209}, {"darkviolet",148,0,211},
        {"deeppink",255,20,147}, {"deepskyblue",0,191,255}, {"dimgray",105,105,105}, {"dimgrey",105,105,105},
        {"dodgerblue",30,144,255}, {"firebrick",178,34,34}, {"floralwhite",255,250,240}, {"forestgreen",34,139,34},
        {"fuchsia",255,0,255}, {"gainsboro",220,220,220}, {"ghostwhite",248,248,255}, {"gold",255,215,0},
        {"goldenrod",218,165,32}, {"greenyellow",173,255,47}, {"honeydew",240,255,240}, {"hotpink",255,105,180},
        {"indianred",205,92,92}, {"indigo",75,0,130}, {"ivory",255,255,240}, {"khaki",240,230,140}, {"lavender",230,230,250},
        {"lavenderblush",255,240,245}, {"lawngreen",124,252,0}, {"lemonchiffon",255,250,205}, {"lightblue",173,216,230},
        {"lightcoral",240,128,128}, {"lightcyan",224,255,255}, {"lightgoldenrodyellow",250,250,210}, {"lightgray",211,211,211},
        {"lightgreen",144,238,144}, {"lightgrey",211,211,211}, {"lightpink",255,182,193}, {"lightsalmon",255,160,122},
        {"lightseagreen",32,178,170}, {"lightskyblue",135,206,250}, {"lightslategray",119,136,153},
        {"lightslategrey",119,136,153}, {"lightsteelblue",176,196,222}, {"lightyellow",255,255,224}, {"limegreen",50,205,50},
        {"linen",250,240,230}, {"magenta",255,0,255}, {"mediumaquamarine",102,205,170}, {"mediumblue",0,0,205},
        {"mediumorchid",186,85,211}, {"mediumpurple",147,112,219}, {"mediumseagreen",60,179,113},
        {"mediumslateblue",123,104,238}, {"mediumspringgreen",0,250,154}, {"mediumturquoise",72,209,204},
        {"mediumvioletred",199,21,133}, {"midnightblue",25,25,112}, {"mintcream",245,255,250}, {"mistyrose",255,228,225},
        {"moccasin",255,228,181}, {"navajowhite",255,222,173}, {"oldlace",253,245,230}, {"olive",128,128,0},
        {"olivedrab",107,142,35}, {"orangered",255,69,0}, {"orchid",218,112,214}, {"palegoldenrod",238,232,170},
        {"palegreen",152,251,152}, {"paleturquoise",175,238,238}, {"palevioletred",219,112,147}, {"papayawhip",255,239,213},
        {"peachpuff",255,218,185}, {"peru",205,133,63}, {"pink",255,192,203}, {"plum",221,160,221}, {"powderblue",176,224,230},
        {"rebeccapurple",102,51,153}, {"rosybrown",188,143,143}, {"royalblue",65,105,225}, {"saddlebrown",139,69,19},
        {"salmon",250,128,114}, {"sandybrown",244,164,96}, {"seagreen",46,139,87}, {"seashell",255,245,238},
        {"sienna",160,82,45}, {"skyblue",135,206,235}, {"slateblue",106,90,205}, {"slategray",112,128,144},
        {"slategrey",112,128,144}, {"snow",255,250,250}, {"springgreen",0,255,127}, {"steelblue",70,130,180},
        {"tan",210,180,140}, {"thistle",216,191,216}, {"tomato",255,99,71}, {"turquoise",64,224,208}, {"violet",238,130,238},
        {"wheat",245,222,179}, {"whitesmoke",245,245,245}, {"yellowgreen",154,205,50},
        {NULL,0,0,0}
    };
    for (int i = 0; named[i].name; i++) {
        if (strcasecmp(str, named[i].name) == 0) { c.r = named[i].r; c.g = named[i].g; c.b = named[i].b; if (strcasecmp(str,"transparent")==0) c.a=0; *out = c; return true; }
    }
    return false;
}

eb_color_t eb_css_parse_color(const char *str) {
    eb_color_t c = {0, 0, 0, 255};
    parse_color_value(str, &c);
    return c;
}

/* The background shorthand ("#fff url(a.png) no-repeat", "none") sets the
 * background color from its color component, or to transparent when it has
 * none. Words are split on spaces outside parentheses. */
static eb_color_t background_shorthand_color(const char *value) {
    eb_color_t none = {0, 0, 0, 0};
    const char *p = value;
    while (*p) {
        while (*p && isspace((unsigned char)*p)) p++;
        if (!*p) break;
        char word[EB_CSS_MAX_VALUE] = {0};
        size_t n = 0;
        int depth = 0;
        while (*p && (depth > 0 || !isspace((unsigned char)*p))) {
            if (*p == '(') depth++;
            else if (*p == ')' && depth > 0) depth--;
            if (n < sizeof(word) - 1) word[n++] = *p;
            p++;
        }
        eb_color_t c;
        if (parse_color_value(word, &c)) return c;
    }
    return none;
}

int eb_css_parse_length(const char *str) { if (!str) return 0; while (isspace((unsigned char)*str)) str++; return atoi(str); }

/* The margin and padding shorthands take 1 to 4 lengths: top, right, bottom,
 * left. A missing right copies top, a missing bottom copies top and a missing
 * left copies right ("4px 8px" is 4 top and bottom, 8 left and right). */
static eb_edges_t parse_edges_shorthand(const char *value) {
    int v[4] = {0, 0, 0, 0};
    int n = 0;
    const char *p = value;
    while (*p && n < 4) {
        while (*p && isspace((unsigned char)*p)) p++;
        if (!*p || *p == '!') break; /* end, or "!important" */
        v[n++] = eb_css_parse_length(p);
        while (*p && !isspace((unsigned char)*p)) p++;
    }
    if (n < 2) v[1] = v[0];
    if (n < 3) v[2] = v[0];
    if (n < 4) v[3] = v[1];
    return (eb_edges_t){v[0], v[1], v[2], v[3]};
}

int eb_css_compute_specificity(const char *selector) {
    if (!selector) return 0;
    int ids=0, classes=0, elements=0;
    const char *p = selector;
    while (*p) {
        if (*p=='#') { ids++; p++; while (*p&&(isalnum((unsigned char)*p)||*p=='-'||*p=='_')) p++; }
        else if (*p=='.') { classes++; p++; while (*p&&(isalnum((unsigned char)*p)||*p=='-'||*p=='_')) p++; }
        else if (*p=='[') { classes++; while (*p&&*p!=']') p++; if (*p) p++; }
        else if (*p==':') { classes++; p++; while (*p&&(isalnum((unsigned char)*p)||*p=='-')) p++; }
        else if (*p=='>'||*p=='+'||*p=='~'||*p=='*') { p++; }
        else if (isalpha((unsigned char)*p)) { elements++; while (*p&&(isalnum((unsigned char)*p)||*p=='-')) p++; }
        else { p++; }
    }
    return (ids*100)+(classes*10)+elements;
}

/* The rule just added may hold a list ("h1, h2"). Each selector becomes a rule
 * of its own, with its own specificity. Commas inside (), [] and quotes do not
 * separate. Selectors that no longer fit in the table are dropped. */
static void split_selector_list(eb_stylesheet_t *ss) {
    eb_css_rule_t *first = &ss->rules[ss->rule_count - 1];
    char list[EB_CSS_MAX_SELECTOR];
    memcpy(list, first->selector, sizeof(list));
    char *start = list, quote = 0;
    int depth = 0;
    bool more = true, used_first = false;
    for (char *p = list; more; p++) {
        char c = *p;
        if (c && quote) { if (c == quote) quote = 0; continue; }
        if (c == '"' || c == '\'') { quote = c; continue; }
        if (c == '(' || c == '[') depth++;
        else if ((c == ')' || c == ']') && depth > 0) depth--;
        if (c && (c != ',' || depth > 0)) continue;
        more = c != '\0';
        *p = '\0';
        trim(start);
        if (*start) {
            eb_css_rule_t *rule = first;
            if (used_first) {
                if (ss->rule_count >= EB_CSS_MAX_RULES) return;
                rule = &ss->rules[ss->rule_count++];
                *rule = *first;
            }
            memset(rule->selector, 0, sizeof(rule->selector));
            memcpy(rule->selector, start, strlen(start));
            rule->specificity = eb_css_compute_specificity(start);
            used_first = true;
        }
        start = p + 1;
    }
}

eb_computed_style_t eb_css_default_style(const char *tag) {
    eb_computed_style_t s;
    memset(&s, 0, sizeof(s));
    s.color = (eb_color_t){0,0,0,255}; s.background_color = (eb_color_t){0,0,0,0};
    s.display = EB_DISPLAY_INLINE; s.position = EB_POSITION_STATIC; s.css_float = EB_FLOAT_NONE;
    s.overflow = EB_OVERFLOW_VISIBLE; s.font_size = 16; s.font_weight = EB_FONT_WEIGHT_NORMAL;
    s.font_style = EB_FONT_STYLE_NORMAL; s.text_align = EB_TEXT_ALIGN_LEFT;
    s.text_decoration = EB_TEXT_DECORATION_NONE; s.text_transform = EB_TEXT_TRANSFORM_NONE;
    s.list_style = EB_LIST_STYLE_NONE; s.width_auto = true; s.height_auto = true; s.opacity = 255;
    s.flex_direction = EB_FLEX_DIRECTION_ROW; s.justify_content = EB_JUSTIFY_FLEX_START; s.align_items = EB_ALIGN_STRETCH;
    if (!tag) return s;
    const char *block_tags[] = {"html","body","div","p","h1","h2","h3","h4","h5","h6","ul","ol","section","article",
        "header","footer","nav","main","aside","form","blockquote","pre","hr","figure","figcaption","details","summary","fieldset","address",NULL};
    for (int i = 0; block_tags[i]; i++) { if (strcasecmp(tag, block_tags[i]) == 0) { s.display = EB_DISPLAY_BLOCK; break; } }
    if (strcasecmp(tag,"li")==0) { s.display=EB_DISPLAY_LIST_ITEM; s.margin.left=40; s.list_style=EB_LIST_STYLE_DISC; }
    else if (strcasecmp(tag,"table")==0) { s.display=EB_DISPLAY_TABLE; s.border_width=1; }
    else if (strcasecmp(tag,"tr")==0) { s.display=EB_DISPLAY_TABLE_ROW; }
    else if (strcasecmp(tag,"td")==0||strcasecmp(tag,"th")==0) { s.display=EB_DISPLAY_TABLE_CELL; s.padding=(eb_edges_t){1,4,1,4};
        if (strcasecmp(tag,"th")==0) { s.font_weight=EB_FONT_WEIGHT_BOLD; s.text_align=EB_TEXT_ALIGN_CENTER; } }
    else if (strcasecmp(tag,"h1")==0) { s.font_size=32; s.font_weight=EB_FONT_WEIGHT_BOLD; s.margin.top=21; s.margin.bottom=21; }
    else if (strcasecmp(tag,"h2")==0) { s.font_size=24; s.font_weight=EB_FONT_WEIGHT_BOLD; s.margin.top=19; s.margin.bottom=19; }
    else if (strcasecmp(tag,"h3")==0) { s.font_size=19; s.font_weight=EB_FONT_WEIGHT_BOLD; s.margin.top=18; s.margin.bottom=18; }
    else if (strcasecmp(tag,"h4")==0) { s.font_size=16; s.font_weight=EB_FONT_WEIGHT_BOLD; s.margin.top=21; s.margin.bottom=21; }
    else if (strcasecmp(tag,"h5")==0) { s.font_size=13; s.font_weight=EB_FONT_WEIGHT_BOLD; }
    else if (strcasecmp(tag,"h6")==0) { s.font_size=11; s.font_weight=EB_FONT_WEIGHT_BOLD; }
    else if (strcasecmp(tag,"p")==0) { s.margin.top=16; s.margin.bottom=16; }
    else if (strcasecmp(tag,"b")==0||strcasecmp(tag,"strong")==0) { s.font_weight=EB_FONT_WEIGHT_BOLD; }
    else if (strcasecmp(tag,"i")==0||strcasecmp(tag,"em")==0) { s.font_style=EB_FONT_STYLE_ITALIC; }
    else if (strcasecmp(tag,"u")==0) { s.text_decoration=EB_TEXT_DECORATION_UNDERLINE; }
    else if (strcasecmp(tag,"s")==0||strcasecmp(tag,"del")==0) { s.text_decoration=EB_TEXT_DECORATION_LINE_THROUGH; }
    else if (strcasecmp(tag,"a")==0) { s.color=(eb_color_t){0,0,238,255}; s.text_decoration=EB_TEXT_DECORATION_UNDERLINE; }
    else if (strcasecmp(tag,"hr")==0) { s.border_width=1; s.border_color=(eb_color_t){128,128,128,255}; s.margin.top=8; s.margin.bottom=8; }
    else if (strcasecmp(tag,"body")==0) { s.margin.top=8; s.margin.right=8; s.margin.bottom=8; s.margin.left=8; }
    else if (strcasecmp(tag,"pre")==0||strcasecmp(tag,"code")==0) { s.margin.top=16; s.margin.bottom=16; }
    else if (strcasecmp(tag,"blockquote")==0) { s.margin.top=16; s.margin.bottom=16; s.margin.left=40; s.margin.right=40; }
    else if (strcasecmp(tag,"ol")==0) { s.list_style=EB_LIST_STYLE_DECIMAL; s.margin.top=16; s.margin.bottom=16; }
    else if (strcasecmp(tag,"ul")==0) { s.list_style=EB_LIST_STYLE_DISC; s.margin.top=16; s.margin.bottom=16; }
    else if (strcasecmp(tag,"mark")==0) { s.background_color=(eb_color_t){255,255,0,255}; }
    return s;
}

/* width and height: a length, or a word that means "from the content". */
static void apply_size(int *size, bool *is_auto, const char *value) {
    static const char *const from_content[] = {"auto","fit-content","max-content","min-content","initial","unset",NULL};
    if (isdigit((unsigned char)*value)||*value=='.'||*value=='+') { *size=eb_css_parse_length(value); *is_auto=false; return; }
    for (int i = 0; from_content[i]; i++) if (strcasecmp(value,from_content[i])==0) *is_auto=true;
}

static void apply_property(eb_computed_style_t *s, const char *name, const char *value) {
    if (!s||!name||!value) return;
    /* Property names are ASCII case-insensitive. */
    char lower[EB_CSS_MAX_VALUE]; size_t n=0;
    for (; name[n]&&n<sizeof(lower)-1; n++) lower[n]=(name[n]>='A'&&name[n]<='Z')?(char)(name[n]+('a'-'A')):name[n];
    lower[n]='\0'; name=lower;
    /* A color value this parser does not understand ("rgba(...)", "hsl(...)")
     * leaves the property as it was, as CSS ignores an invalid declaration. */
    if (strcmp(name,"color")==0) { eb_color_t c; if (parse_color_value(value,&c)) s->color=c; }
    else if (strcmp(name,"background-color")==0) { eb_color_t c; if (parse_color_value(value,&c)) s->background_color=c; }
    else if (strcmp(name,"background")==0) s->background_color=background_shorthand_color(value);
    else if (strcmp(name,"font-size")==0) s->font_size=eb_css_parse_length(value);
    else if (strcmp(name,"font-weight")==0) s->font_weight=(strcasecmp(value,"bold")==0||atoi(value)>=700)?EB_FONT_WEIGHT_BOLD:EB_FONT_WEIGHT_NORMAL;
    else if (strcmp(name,"font-style")==0) s->font_style=(strcasecmp(value,"italic")==0)?EB_FONT_STYLE_ITALIC:EB_FONT_STYLE_NORMAL;
    else if (strcmp(name,"text-align")==0) {
        if (strcasecmp(value,"center")==0) s->text_align=EB_TEXT_ALIGN_CENTER;
        else if (strcasecmp(value,"right")==0) s->text_align=EB_TEXT_ALIGN_RIGHT;
        else if (strcasecmp(value,"justify")==0) s->text_align=EB_TEXT_ALIGN_JUSTIFY;
        else s->text_align=EB_TEXT_ALIGN_LEFT;
    }
    else if (strcmp(name,"text-decoration")==0) {
        if (strcasecmp(value,"underline")==0) s->text_decoration=EB_TEXT_DECORATION_UNDERLINE;
        else if (strcasecmp(value,"line-through")==0) s->text_decoration=EB_TEXT_DECORATION_LINE_THROUGH;
        else if (strcasecmp(value,"overline")==0) s->text_decoration=EB_TEXT_DECORATION_OVERLINE;
        else s->text_decoration=EB_TEXT_DECORATION_NONE;
    }
    else if (strcmp(name,"text-transform")==0) {
        if (strcasecmp(value,"uppercase")==0) s->text_transform=EB_TEXT_TRANSFORM_UPPERCASE;
        else if (strcasecmp(value,"lowercase")==0) s->text_transform=EB_TEXT_TRANSFORM_LOWERCASE;
        else if (strcasecmp(value,"capitalize")==0) s->text_transform=EB_TEXT_TRANSFORM_CAPITALIZE;
        else s->text_transform=EB_TEXT_TRANSFORM_NONE;
    }
    else if (strcmp(name,"display")==0) {
        if (strcasecmp(value,"block")==0) s->display=EB_DISPLAY_BLOCK;
        else if (strcasecmp(value,"inline")==0) s->display=EB_DISPLAY_INLINE;
        else if (strcasecmp(value,"inline-block")==0) s->display=EB_DISPLAY_INLINE_BLOCK;
        else if (strcasecmp(value,"none")==0) s->display=EB_DISPLAY_NONE;
        else if (strcasecmp(value,"flex")==0) s->display=EB_DISPLAY_FLEX;
        else if (strcasecmp(value,"table")==0) s->display=EB_DISPLAY_TABLE;
        else if (strcasecmp(value,"table-row")==0) s->display=EB_DISPLAY_TABLE_ROW;
        else if (strcasecmp(value,"table-cell")==0) s->display=EB_DISPLAY_TABLE_CELL;
        else if (strcasecmp(value,"list-item")==0) s->display=EB_DISPLAY_LIST_ITEM;
    }
    else if (strcmp(name,"position")==0) {
        if (strcasecmp(value,"relative")==0) s->position=EB_POSITION_RELATIVE;
        else if (strcasecmp(value,"absolute")==0) s->position=EB_POSITION_ABSOLUTE;
        else if (strcasecmp(value,"fixed")==0) s->position=EB_POSITION_FIXED;
        else s->position=EB_POSITION_STATIC;
    }
    else if (strcmp(name,"float")==0) { if (strcasecmp(value,"left")==0) s->css_float=EB_FLOAT_LEFT; else if (strcasecmp(value,"right")==0) s->css_float=EB_FLOAT_RIGHT; else s->css_float=EB_FLOAT_NONE; }
    else if (strcmp(name,"overflow")==0) { if (strcasecmp(value,"hidden")==0) s->overflow=EB_OVERFLOW_HIDDEN; else if (strcasecmp(value,"scroll")==0) s->overflow=EB_OVERFLOW_SCROLL; else if (strcasecmp(value,"auto")==0) s->overflow=EB_OVERFLOW_AUTO; else s->overflow=EB_OVERFLOW_VISIBLE; }
    else if (strcmp(name,"z-index")==0) s->z_index=atoi(value);
    else if (strcmp(name,"opacity")==0) { float f=(float)atof(value); s->opacity=(int)(f<0?0:f>1.0f?255:f*255); }
    else if (strcmp(name,"margin")==0) s->margin=parse_edges_shorthand(value);
    else if (strcmp(name,"margin-top")==0) s->margin.top=eb_css_parse_length(value);
    else if (strcmp(name,"margin-right")==0) s->margin.right=eb_css_parse_length(value);
    else if (strcmp(name,"margin-bottom")==0) s->margin.bottom=eb_css_parse_length(value);
    else if (strcmp(name,"margin-left")==0) s->margin.left=eb_css_parse_length(value);
    else if (strcmp(name,"padding")==0) s->padding=parse_edges_shorthand(value);
    else if (strcmp(name,"padding-top")==0) s->padding.top=eb_css_parse_length(value);
    else if (strcmp(name,"padding-right")==0) s->padding.right=eb_css_parse_length(value);
    else if (strcmp(name,"padding-bottom")==0) s->padding.bottom=eb_css_parse_length(value);
    else if (strcmp(name,"padding-left")==0) s->padding.left=eb_css_parse_length(value);
    else if (strcmp(name,"width")==0) apply_size(&s->width,&s->width_auto,value);
    else if (strcmp(name,"height")==0) apply_size(&s->height,&s->height_auto,value);
    else if (strcmp(name,"border-width")==0) s->border_width=eb_css_parse_length(value);
    else if (strcmp(name,"border-color")==0) { eb_color_t c; if (parse_color_value(value,&c)) s->border_color=c; }
    else if (strcmp(name,"border-radius")==0) s->border_radius=eb_css_parse_length(value);
    else if (strcmp(name,"line-height")==0) s->line_height=eb_css_parse_length(value);
    else if (strcmp(name,"list-style")==0||strcmp(name,"list-style-type")==0) {
        if (strcasecmp(value,"none")==0) s->list_style=EB_LIST_STYLE_NONE; else if (strcasecmp(value,"disc")==0) s->list_style=EB_LIST_STYLE_DISC;
        else if (strcasecmp(value,"circle")==0) s->list_style=EB_LIST_STYLE_CIRCLE; else if (strcasecmp(value,"square")==0) s->list_style=EB_LIST_STYLE_SQUARE;
        else if (strcasecmp(value,"decimal")==0) s->list_style=EB_LIST_STYLE_DECIMAL;
    }
    else if (strcmp(name,"flex-direction")==0) { if (strcasecmp(value,"column")==0) s->flex_direction=EB_FLEX_DIRECTION_COLUMN; else if (strcasecmp(value,"row-reverse")==0) s->flex_direction=EB_FLEX_DIRECTION_ROW_REVERSE; else if (strcasecmp(value,"column-reverse")==0) s->flex_direction=EB_FLEX_DIRECTION_COLUMN_REVERSE; else s->flex_direction=EB_FLEX_DIRECTION_ROW; }
    else if (strcmp(name,"justify-content")==0) { if (strcasecmp(value,"center")==0) s->justify_content=EB_JUSTIFY_CENTER; else if (strcasecmp(value,"flex-end")==0) s->justify_content=EB_JUSTIFY_FLEX_END; else if (strcasecmp(value,"space-between")==0) s->justify_content=EB_JUSTIFY_SPACE_BETWEEN; else if (strcasecmp(value,"space-around")==0) s->justify_content=EB_JUSTIFY_SPACE_AROUND; else s->justify_content=EB_JUSTIFY_FLEX_START; }
    else if (strcmp(name,"align-items")==0) { if (strcasecmp(value,"center")==0) s->align_items=EB_ALIGN_CENTER; else if (strcasecmp(value,"flex-start")==0) s->align_items=EB_ALIGN_FLEX_START; else if (strcasecmp(value,"flex-end")==0) s->align_items=EB_ALIGN_FLEX_END; else if (strcasecmp(value,"baseline")==0) s->align_items=EB_ALIGN_BASELINE; else s->align_items=EB_ALIGN_STRETCH; }
    else if (strcmp(name,"flex-grow")==0) s->flex_grow=atoi(value);
    else if (strcmp(name,"gap")==0) s->gap=eb_css_parse_length(value);
}

bool eb_css_parse(eb_stylesheet_t *ss, const char *css, size_t len) {
    if (!ss||!css||len==0) return false;
    size_t pos = 0;
    while (pos < len && ss->rule_count < EB_CSS_MAX_RULES) {
        while (pos < len && isspace((unsigned char)css[pos])) pos++;
        if (pos >= len) break;
        if (css[pos]=='/'&&pos+1<len&&css[pos+1]=='*') { pos+=2; while (pos+1<len&&!(css[pos]=='*'&&css[pos+1]=='/')) pos++; if (pos+1<len) pos+=2; continue; }
        if (css[pos]=='@') { while (pos<len&&css[pos]!='{') pos++; if (pos<len) { pos++; int depth=1; while (pos<len&&depth>0) { if (css[pos]=='{') depth++; else if (css[pos]=='}') depth--; pos++; } } continue; }
        char sel[EB_CSS_MAX_SELECTOR]={0}; size_t si=0;
        while (pos<len&&css[pos]!='{'&&si<EB_CSS_MAX_SELECTOR-1) sel[si++]=css[pos++];
        sel[si]='\0'; trim(sel); if (pos>=len||css[pos]!='{') break; pos++;
        eb_css_rule_t *rule = &ss->rules[ss->rule_count];
        strncpy(rule->selector, sel, EB_CSS_MAX_SELECTOR-1);
        rule->specificity = eb_css_compute_specificity(sel);
        while (pos<len&&css[pos]!='}'&&rule->prop_count<EB_CSS_MAX_PROPERTIES) {
            while (pos<len&&isspace((unsigned char)css[pos])) pos++;
            if (pos>=len||css[pos]=='}') break;
            char name[EB_CSS_MAX_VALUE]={0}; size_t ni=0;
            while (pos<len&&css[pos]!=':'&&css[pos]!='}'&&ni<EB_CSS_MAX_VALUE-1) name[ni++]=css[pos++];
            name[ni]='\0'; trim(name); if (pos>=len||css[pos]!=':') break; pos++;
            char value[EB_CSS_MAX_VALUE]={0}; size_t vi=0;
            while (pos<len&&css[pos]!=';'&&css[pos]!='}'&&vi<EB_CSS_MAX_VALUE-1) value[vi++]=css[pos++];
            value[vi]='\0'; trim(value); if (pos<len&&css[pos]==';') pos++;
            if (name[0]&&value[0]) { strncpy(rule->properties[rule->prop_count].name,name,EB_CSS_MAX_VALUE-1); strncpy(rule->properties[rule->prop_count].value,value,EB_CSS_MAX_VALUE-1); rule->prop_count++; }
        }
        if (pos<len&&css[pos]=='}') pos++;
        ss->rule_count++;
        split_selector_list(ss);
    }
    return true;
}

/* True if the space-separated class list contains name as a whole entry.
 * strstr() on the list also matched part of a longer name, so .hidden
 * applied to class="not-hidden" and .btn to class="btn-primary". */
static bool class_list_contains(const char *list, const char *name) {
    size_t n = name ? strlen(name) : 0;
    if (!list || n == 0) return false;
    const char *p = list;
    while (*p) {
        while (*p && isspace((unsigned char)*p)) p++;
        const char *start = p;
        while (*p && !isspace((unsigned char)*p)) p++;
        if ((size_t)(p - start) == n && strncmp(start, name, n) == 0) return true;
    }
    return false;
}

static bool selector_matches(const char *selector, const char *tag, const char *id, const char *class_name) {
    if (!selector||!tag) return false;
    const char *last = selector+strlen(selector)-1;
    while (last>selector&&isspace((unsigned char)*last)) last--;
    const char *start = last;
    while (start>selector&&!isspace((unsigned char)*(start-1))&&*(start-1)!='>') start--;
    char part[EB_CSS_MAX_SELECTOR]={0};
    size_t plen = (size_t)(last-start+1);
    if (plen>=EB_CSS_MAX_SELECTOR) plen=EB_CSS_MAX_SELECTOR-1;
    strncpy(part, start, plen);
    const char *p = part; bool has_constraint = false;
    while (*p) {
        if (*p=='#') { has_constraint=true; p++; char id_buf[EB_CSS_MAX_TAG_LEN]={0}; size_t i=0; while (*p&&*p!='.'&&*p!='#'&&i<EB_CSS_MAX_TAG_LEN-1) id_buf[i++]=*p++; if (!id||strcmp(id_buf,id)!=0) return false; }
        else if (*p=='.') { has_constraint=true; p++; char cls[EB_CSS_MAX_TAG_LEN]={0}; size_t i=0; while (*p&&*p!='.'&&*p!='#'&&i<EB_CSS_MAX_TAG_LEN-1) cls[i++]=*p++; if (!class_list_contains(class_name,cls)) return false; }
        else if (*p=='*') { has_constraint=true; p++; }
        else if (isalpha((unsigned char)*p)) { has_constraint=true; char tb[EB_CSS_MAX_TAG_LEN]={0}; size_t i=0; while (*p&&isalnum((unsigned char)*p)&&i<EB_CSS_MAX_TAG_LEN-1) tb[i++]=(char)tolower((unsigned char)*p++); if (strcasecmp(tb,tag)!=0) return false; }
        else { p++; }
    }
    return has_constraint;
}

typedef struct { int specificity; int rule_index; } eb_rule_match_t;
static int compare_matches(const void *a, const void *b) { const eb_rule_match_t *ma=(const eb_rule_match_t *)a; const eb_rule_match_t *mb=(const eb_rule_match_t *)b; if (ma->specificity!=mb->specificity) return ma->specificity-mb->specificity; return ma->rule_index-mb->rule_index; }

/* Applies the matching rules of ss on top of the starting style s. */
static eb_computed_style_t resolve_onto(eb_computed_style_t s, const eb_stylesheet_t *ss, const char *tag, const char *id, const char *class_name) {
    if (!ss) return s;
    eb_rule_match_t matches[EB_CSS_MAX_RULES]; int match_count=0;
    for (int i=0; i<ss->rule_count; i++) { if (selector_matches(ss->rules[i].selector,tag,id,class_name)) { matches[match_count].specificity=ss->rules[i].specificity; matches[match_count].rule_index=i; match_count++; } }
    qsort(matches,(size_t)match_count,sizeof(eb_rule_match_t),compare_matches);
    for (int m=0; m<match_count; m++) { const eb_css_rule_t *rule=&ss->rules[matches[m].rule_index]; for (int j=0; j<rule->prop_count; j++) apply_property(&s,rule->properties[j].name,rule->properties[j].value); }
    return s;
}

eb_computed_style_t eb_css_resolve_style(const eb_stylesheet_t *ss, const char *tag, const char *id, const char *class_name) {
    return resolve_onto(eb_css_default_style(tag), ss, tag, id, class_name);
}

/* An inherited property takes the parent's value unless the tag's default
 * style sets it. The author rules then apply on top, so a rule wins even when
 * it sets a property to its initial value. */
eb_computed_style_t eb_css_resolve_style_inherited(const eb_stylesheet_t *ss, const char *tag, const char *id, const char *class_name, const eb_computed_style_t *parent_style) {
    eb_computed_style_t s = eb_css_default_style(tag);
    if (parent_style) {
        eb_computed_style_t def = eb_css_default_style(NULL);
        if (s.color.r==def.color.r&&s.color.g==def.color.g&&s.color.b==def.color.b&&s.color.a==def.color.a) s.color=parent_style->color;
        if (s.font_size==def.font_size) s.font_size=parent_style->font_size;
        if (s.font_weight==def.font_weight) s.font_weight=parent_style->font_weight;
        if (s.font_style==def.font_style) s.font_style=parent_style->font_style;
        if (s.text_align==def.text_align) s.text_align=parent_style->text_align;
        if (s.line_height==0&&parent_style->line_height!=0) s.line_height=parent_style->line_height;
        if (s.list_style==EB_LIST_STYLE_NONE&&parent_style->list_style!=EB_LIST_STYLE_NONE) s.list_style=parent_style->list_style;
        if (s.text_transform==EB_TEXT_TRANSFORM_NONE) s.text_transform=parent_style->text_transform;
    }
    return resolve_onto(s, ss, tag, id, class_name);
}

void eb_css_apply_inline_style(eb_computed_style_t *style, const char *inline_css) {
    if (!style||!inline_css) return;
    char buf[EB_CSS_MAX_VALUE*2]; strncpy(buf,inline_css,sizeof(buf)-1); buf[sizeof(buf)-1]='\0';
    char *p = buf;
    while (*p) {
        while (*p&&isspace((unsigned char)*p)) p++; if (!*p) break;
        char *ns=p; while (*p&&*p!=':') p++; if (!*p) break; *p='\0';
        char name[EB_CSS_MAX_VALUE]={0}; strncpy(name,ns,EB_CSS_MAX_VALUE-1); trim(name); p++;
        while (*p&&isspace((unsigned char)*p)) p++; char *vs=p; while (*p&&*p!=';') p++; if (*p) { *p='\0'; p++; }
        char value[EB_CSS_MAX_VALUE]={0}; strncpy(value,vs,EB_CSS_MAX_VALUE-1); trim(value);
        if (name[0]&&value[0]) apply_property(style,name,value);
    }
}
