#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include "pogo_types.h"
#include "data_loader.h"

/* =========================================================================
 * 1. AST DÜĞÜM OLUŞTURMA FONKSİYONLARI
 * ========================================================================= */

FilterNode* create_logic_node(NodeType type, FilterNode *left, FilterNode *right) {
    FilterNode *node = (FilterNode*)malloc(sizeof(FilterNode));
    if (!node) {
        fprintf(stderr, "Bellek tahsisi basarisiz!\n");
        exit(EXIT_FAILURE);
    }
    node->type = type;
    node->left = left;
    node->right = right;
    node->min_val = 0;
    node->max_val = 0;
    node->string_val[0] = '\0';
    node->bool_val = false;
    return node;
}

FilterNode* create_range_node(NodeType type, int min_val, int max_val) {
    FilterNode *node = (FilterNode*)malloc(sizeof(FilterNode));
    if (!node) {
        fprintf(stderr, "Bellek tahsisi basarisiz!\n");
        exit(EXIT_FAILURE);
    }
    node->type = type;
    node->left = NULL;
    node->right = NULL;
    node->min_val = min_val;
    node->max_val = max_val;
    node->string_val[0] = '\0';
    node->bool_val = false;
    return node;
}

FilterNode* create_string_node(NodeType type, const char *str) {
    FilterNode *node = (FilterNode*)malloc(sizeof(FilterNode));
    if (!node) {
        fprintf(stderr, "Bellek tahsisi basarisiz!\n");
        exit(EXIT_FAILURE);
    }
    node->type = type;
    node->left = NULL;
    node->right = NULL;
    node->min_val = 0;
    node->max_val = 0;
    strncpy(node->string_val, str, MAX_STR_LEN - 1);
    node->string_val[MAX_STR_LEN - 1] = '\0';
    node->bool_val = false;
    return node;
}

FilterNode* create_int_node(NodeType type, int val) {
    FilterNode *node = (FilterNode*)malloc(sizeof(FilterNode));
    if (!node) {
        fprintf(stderr, "Bellek tahsisi basarisiz!\n");
        exit(EXIT_FAILURE);
    }
    node->type = type;
    node->left = NULL;
    node->right = NULL;
    node->min_val = val;
    node->max_val = val;
    node->string_val[0] = '\0';
    node->bool_val = false;
    return node;
}

FilterNode* create_bool_node(NodeType type, bool val) {
    FilterNode *node = (FilterNode*)malloc(sizeof(FilterNode));
    if (!node) {
        fprintf(stderr, "Bellek tahsisi basarisiz!\n");
        exit(EXIT_FAILURE);
    }
    node->type = type;
    node->left = NULL;
    node->right = NULL;
    node->min_val = 0;
    node->max_val = 0;
    node->string_val[0] = '\0';
    node->bool_val = val;
    return node;
}

/* =========================================================================
 * 2. AST BELLEK TEMİZLEME FONKSİYONU
 * ========================================================================= */

void free_ast(FilterNode *root) {
    if (root == NULL) {
        return;
    }
    free_ast(root->left);
    free_ast(root->right);
    free(root);
}

/* =========================================================================
 * 3. DEĞERLENDİRME FONKSİYONU
 * ========================================================================= */

bool evaluate_pokemon(const PokemonInstance *inst, const PokemonBase *base, const FilterNode *root) {
    if (root == NULL) {
        return true;
    }

    switch (root->type) {
        // --- MANTIKSAL OPERATÖRLER ---
        case NODE_AND:
            return evaluate_pokemon(inst, base, root->left) && evaluate_pokemon(inst, base, root->right);

        case NODE_OR:
            return evaluate_pokemon(inst, base, root->left) || evaluate_pokemon(inst, base, root->right);

        case NODE_NOT:
            return !evaluate_pokemon(inst, base, root->left);

        // --- TAMSAYI ARALIKLARI ---
        case NODE_CP_RANGE:
            return inst->cp >= root->min_val && inst->cp <= root->max_val;

        case NODE_HP_RANGE:
            return inst->hp >= root->min_val && inst->hp <= root->max_val;

        case NODE_AGE_RANGE:
            return inst->catch_days_ago >= root->min_val && inst->catch_days_ago <= root->max_val;

        case NODE_YEAR_RANGE:
            return inst->catch_year >= root->min_val && inst->catch_year <= root->max_val;

        case NODE_ID_RANGE:
            return base->poke_id >= root->min_val && base->poke_id <= root->max_val;

        // --- IV YILDIZLARI ---
        case NODE_IV_STAR: {
            int total = inst->iv_attack + inst->iv_defense + inst->iv_hp;
            int star = -1;

            if (total >= 0 && total <= 22) star = 0;
            else if (total >= 23 && total <= 29) star = 1;
            else if (total >= 30 && total <= 36) star = 2;
            else if (total >= 37 && total <= 44) star = 3;
            else if (total == 45) star = 4;

            return star == root->min_val;
        }

        // --- STRING EŞLEŞMELERİ ---
        case NODE_STRING_MATCH: {
            const char *search_str = root->string_val;

            // Hareket (Move) Araması (Örn: "@bite")
            if (search_str[0] == '@') {
                const char *move_name = search_str + 1; // Başındaki '@' işaretini atla
                if (strcasecmp(inst->move1, move_name) == 0) return true;
                if (strcasecmp(inst->move2, move_name) == 0) return true;
                if (strcasecmp(inst->move1_type, move_name) == 0) return true;
                if (strcasecmp(inst->move2_type, move_name) == 0) return true;
                return false;
            }

            // Tür ve İsim Araması
            if (strcasecmp(base->type1, search_str) == 0) return true;
            if (base->type2[0] != '\0' && strcasecmp(base->type2, search_str) == 0) return true;
            if (strcasestr(base->name, search_str) != NULL) return true; // İsim için alt dize araması

            return false;
        }

        // --- TÜR ETKİNLİĞİ ZAYIFLIK (<type) ---
        case NODE_WEAK_TO: {
            const char *attacker = root->string_val;
            int m1 = get_type_multiplier(attacker, base->type1);
            int m2 = 100; // İkinci tür yoksa çarpan nötr kalır

            if (base->type2[0] != '\0' && strcasecmp(base->type2, "None") != 0) {
                m2 = get_type_multiplier(attacker, base->type2);
            }

            int final_multiplier = (m1 * m2) / 100;
            return final_multiplier > 100;
        }

        // --- TÜR ETKİNLİĞİ GÜÇLÜLÜK (>type) ---
        case NODE_STRONG_AGAINST: {
            const char *defender = root->string_val;
            int m1 = get_type_multiplier(inst->move1_type, defender);
            int m2 = 100;

            if (inst->move2_type[0] != '\0' && strcasecmp(inst->move2_type, "None") != 0) {
                m2 = get_type_multiplier(inst->move2_type, defender);
            }

            // Hareketlerden herhangi birinin süper etkili olması yeterli
            return (m1 > 100) || (m2 > 100);
        }

        // --- BOOL BAYRAKLARI ---
        case NODE_BOOL_FLAG: {
            if (strcasecmp(root->string_val, "shiny") == 0) return inst->is_shiny;
            if (strcasecmp(root->string_val, "shadow") == 0) return inst->is_shadow;
            if (strcasecmp(root->string_val, "legendary") == 0) return base->is_legendary;
            if (strcasecmp(root->string_val, "mythical") == 0) return base->is_mythical;
            if (strcasecmp(root->string_val, "evolve") == 0) {
                return (base->candy_to_evolve > 0 && inst->candy_count >= base->candy_to_evolve);
            }
            return false;
        }

        default:
            fprintf(stderr, "Bilinmeyen AST dugum turu!\n");
            return false;
    }
}