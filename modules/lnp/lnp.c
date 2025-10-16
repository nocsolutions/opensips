/*
 * Copyright (C) 2019 Nick Altmann
 *
 * This file is part of opensips, a free SIP server.
 *
 * opensips is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version
 *
 * opensips is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301  USA
 *
 */


#include <stdio.h>
#include "../../ut.h"

static int lnp_query(struct sip_msg*, str*, pv_spec_t*);

static int fixup_check_var(void** param);

static int mod_init(void);

static str path = str_init("/var/spool/lnp");

static cmd_export_t cmds[]={
    {"lnp_query",    (cmd_function)lnp_query, {
        {CMD_PARAM_STR,0,0},
        {CMD_PARAM_VAR, fixup_check_var, 0}, {0,0,0}},
        ALL_ROUTES},
    {0,0,{{0,0,0}},0}
};

static param_export_t params[]={
    {"path", STR_PARAM, &path},
    {0,0,0}
};

struct module_exports exports = {
    "lnp",            /* module name */
    MOD_TYPE_DEFAULT, /* class of this module */
    MODULE_VERSION,
    DEFAULT_DLFLAGS,  /* dlopen flags */
    0,                /* load function */
    NULL,             /* OpenSIPS module dependencies */
    cmds,             /* exported functions */
    0,                /* exported async functions */
    params,           /* exported parameters */
    0,                /* exported statistics */
    0,                /* exported MI functions */
    0,                /* exported pseudo-variables */
    0,                /* exported transformations */
    0,                /* extra processes */
    0,                /* module pre-initialization function */
    mod_init,         /* module initialization function */
    0,                /* response function*/
    0,                /* destroy function */
    0,                /* per-child init function */
    0                 /* reload confirm function */
};


/**************************** fixup functions ******************************/
static int fixup_check_var(void** param)
{
    if (((pv_spec_t*)*param)->setf==NULL) {
        LM_ERR("Output parameter is not a writable variable\n");
        return E_SCRIPT;
    }

    return 0;
}

/**************************** module functions ******************************/

static int lnp_query(struct sip_msg *msg, str *number, pv_spec_t *dst )
{
    char filename[256];
    char lrn_s[32] = "";
    uint16_t idx;
    uint64_t lrn;
    pv_value_t dst_val;
    int ret = -1;

    if (number->len == 11) {
        snprintf(filename, sizeof(filename), "%s/%.2s/%.2s/%.2s", path.s, number->s+1, number->s+3, number->s+5);

        FILE *fd = fopen(filename, "rb");
        if (fd) {
            if (fseek(fd, atoi(number->s+7)*2, SEEK_SET) == 0) {
                if (fread((char*)&idx, sizeof(uint16_t), 1, fd) == 1) {
                    if ((idx > 0) && (fseek(fd, 20000+(idx-1)*8, SEEK_SET) == 0)) {
                        if (fread((char*)&lrn, sizeof(uint64_t), 1, fd) == 1) {
                            snprintf(lrn_s, sizeof(lrn_s), "1%ld", lrn);
                            ret = 1;
                        }
                    }
                }
            }
            fclose(fd);
        }
    } else {
        LM_ERR("Wrong lrn length\n");
        ret = -2;
    }

    dst_val.rs.s = lrn_s;
    dst_val.rs.len = strlen(lrn_s);
    dst_val.flags = PV_VAL_STR;

    if (pv_set_value(msg, dst, 0, &dst_val) != 0) {
        LM_ERR("failed to set the output variable!\n");
        ret = -3;
    }

    return ret;
}

static int mod_init(void)
{
    path.len = strlen(path.s);
    return 0;
}
