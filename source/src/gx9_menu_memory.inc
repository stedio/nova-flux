/* Session-only navigation memory; UI task is the sole writer. No saved
 * pointer, recipe, configuration, original firmware state or SD I/O. */
typedef struct {
    u32 browse_cat, browse_slot;
    u8 page, home, tab, edit_row, edit_scroll, edit_child;
    u8 cap_tab, cap_row, row, scroll, aux, shelf_focus;
} gx9_menu_memory_t;
static gx9_menu_memory_t g_menu_last;

static u32 menu_index(u32 n,u32 count){return n<count?n:0u;}
static u32 menu_scroll(u32 row,u32 scroll,u32 count,u32 visible)
{
    u32 max=count>visible?count-visible:0u;
    if(scroll>max)scroll=max;
    if(row<count){if(row<scroll)scroll=row;else if(row>=scroll+visible)scroll=row-visible+1u;}
    return scroll;
}
static __attribute__((noinline)) void gx9_menu_remember(void)
{
    if(!g_ldr.open || g_ui.peek || g_ctrl.active || g_peek_from_lv || g_ft_from_peek)return;
    u32 page=g_ui.page;
    if(page==UI_PAGE_RENAME)page=UI_PAGE_SHELF;
    if(page==UI_PAGE_CAL)page=UI_PAGE_INTERFACE;
    if(page>UI_PAGE_EDIT)page=UI_PAGE_HOME;
    gx9_menu_memory_t *m=&g_menu_last;
    m->page=(u8)page;m->home=(u8)g_ui.home_focus;
    m->tab=(u8)g_edit_tab;m->edit_row=(u8)g_edit_row;m->edit_scroll=(u8)g_edit_scroll;m->edit_child=g_edit_child;
    m->cap_tab=(u8)g_capture_tab;m->cap_row=(u8)g_ext_row;
    m->browse_cat=g_browse_cat;m->browse_slot=g_browse_slot;m->shelf_focus=(u8)g_ui.shelf_focus_cat;
    m->row=m->scroll=m->aux=0u;
    switch(page){
    case UI_PAGE_FINETUNE:m->row=(u8)g_ui.ft_row;m->scroll=(u8)g_ui.ft_scroll;break;
    case UI_PAGE_ADJUST:m->row=(u8)g_ui.adj_row;m->scroll=(u8)g_ui.adj_scroll;break;
    case UI_PAGE_HSL:m->row=(u8)g_ui.hsl_row;m->aux=(u8)g_ui.hsl_band;break;
    case UI_PAGE_COLOR:m->row=(u8)g_ui.fx_row;break;
    case UI_PAGE_STUDIO:m->row=(u8)g_ui.studio_row;break;
    case UI_PAGE_INTERFACE:m->row=g_ui.page==UI_PAGE_CAL?4u:(u8)g_ui.iface_row;m->scroll=(u8)g_ui.iface_scroll;break;
    case UI_PAGE_WATERMARK:m->row=(u8)g_ui.wm_row;m->scroll=(u8)g_ui.wm_scroll;break;
    case UI_PAGE_TOOLS:m->row=(u8)g_ui.tools_row;m->aux=(u8)g_ui.tools_bak_op;break;
    case UI_PAGE_LUT_MGR:m->row=(u8)g_ui.lmgr_row;m->scroll=(u8)g_ui.lmgr_scroll;break;
    case UI_PAGE_PERSONAL:m->row=(u8)g_ui.personal_row;break;
    case UI_PAGE_ASSIST:m->row=(u8)g_ui.assist_row;break;
    case UI_PAGE_GRID:m->row=(u8)g_ui.grid_row;break;
    case UI_PAGE_BIND:m->row=g_ui.bind_row;break;
    default:break;
    }
}
static __attribute__((noinline)) void gx9_menu_restore(void)
{
    const gx9_menu_memory_t *m=&g_menu_last;
    u32 page=m->page;
    if(page>UI_PAGE_EDIT || page==UI_PAGE_CAL || page==UI_PAGE_RENAME)page=UI_PAGE_HOME;
    g_ui.home_focus=menu_index(m->home,HOME_FOCUS_COUNT);
    g_edit_tab=menu_index(m->tab,ED_TABS);
    u32 count=ed_count(g_edit_tab);
    g_edit_row=menu_index(m->edit_row,count+2u);
    g_edit_scroll=menu_scroll(g_edit_row,m->edit_scroll,count,ED_VISIBLE);
    g_edit_child=(page==UI_PAGE_HSL || page==UI_PAGE_COLOR) && m->edit_child==1u;
    g_capture_tab=menu_index(m->cap_tab,2u);
    g_ext_row=menu_index(m->cap_row,cap_count(g_capture_tab));
    g_touch_drag_slider=g_touch_drag_param=0u;
    switch(page){
    case UI_PAGE_SHELF:{
        u32 cat=m->browse_cat,slot=m->browse_slot;
        if(!g_ldr.lut_count || g_ldr.lut_count>MAX_LUTS || g_ldr.cat_count>MAX_CATS ||
           (cat!=CAT_FAV_ID && cat!=CAT_MYLUT_ID && cat>=g_ldr.cat_count)) {page=UI_PAGE_HOME;break;}
        u32 n=0u;
        if(cat==CAT_FAV_ID){if(g_ldr.fav_count>MAX_FAVS){page=UI_PAGE_HOME;break;}n=g_ldr.fav_count;}
        else if(cat==CAT_MYLUT_ID)n=gx9_enabled_cube_count();
        else {const gx9_cat_t *c=&g_cats[cat];if(c->start_idx>=g_ldr.lut_count || c->count>g_ldr.lut_count-c->start_idx){page=UI_PAGE_HOME;break;}n=c->count;}
        if(n){slot=gx9_calc_step_slot(cat,slot,0);if(slot>=g_ldr.lut_count){page=UI_PAGE_HOME;break;}}
        else slot=0u;
        g_browse_cat=cat;g_browse_slot=slot;g_ui.shelf_focus_cat=!n || m->shelf_focus!=0u;
        break;
    }
    case UI_PAGE_FINETUNE:g_ui.ft_row=menu_index(m->row,11u);g_ui.ft_scroll=menu_scroll(g_ui.ft_row,m->scroll,9u,7u);break;
    case UI_PAGE_ADJUST:g_ui.adj_row=menu_index(m->row,8u);g_ui.adj_scroll=menu_scroll(g_ui.adj_row,m->scroll,8u,7u);break;
    case UI_PAGE_HSL:g_ui.studio_row=0u;g_ui.hsl_row=menu_index(m->row,4u);g_ui.hsl_band=menu_index(m->aux,GX9_HSL_BANDS);break;
    case UI_PAGE_COLOR:g_ui.studio_row=1u;g_ui.fx_row=menu_index(m->row,3u);break;
    case UI_PAGE_STUDIO:g_ui.studio_row=menu_index(m->row,2u);break;
    case UI_PAGE_INTERFACE:g_ui.tools_row=0u;g_ui.iface_row=menu_index(m->row,6u);g_ui.iface_scroll=0u;break;
    case UI_PAGE_WATERMARK:g_ui.personal_row=2u;g_ui.wm_row=menu_index(m->row,8u);g_ui.wm_scroll=menu_scroll(g_ui.wm_row,m->scroll,8u,7u);break;
    case UI_PAGE_TOOLS:g_ui.tools_row=menu_index(m->row,5u);g_ui.tools_bak_op=menu_index(m->aux,3u);break;
    case UI_PAGE_LUT_MGR:g_ui.tools_row=1u;count=g_ldr.cube_count;if(count>MAX_SD_CUBES)count=0u;g_ui.lmgr_row=menu_index(m->row,count);g_ui.lmgr_scroll=menu_scroll(g_ui.lmgr_row,m->scroll,count,7u);break;
    case UI_PAGE_PERSONAL:g_ui.personal_row=menu_index(m->row,3u);break;
    case UI_PAGE_ASSIST:g_ui.assist_row=menu_index(m->row,6u);break;
    case UI_PAGE_GRID:g_ui.grid_row=menu_index(m->row,HUD_GRID_COUNT);break;
    case UI_PAGE_BIND:g_ui.tools_row=4u;g_ui.bind_row=(u8)menu_index(m->row,3u);break;
    default:break;
    }
    g_ui.page=page;
}
