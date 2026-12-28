demo_wcmp - 用小程序工程（WXML / WXSS）当窗口的皮肤
==========================================

这个工程只做一件事：用最短的初始化代码教宿主怎么把一个小程序工程接到自己的窗口上。
没有测试代码，全部宿主代码在 main.cpp（约 400 行，分五步，每步有注释）。
设计文档：doc/WCMP.md（§7.3 事件、§10 程序与页面）；宿主指南：doc/INTEGRATION.md §9；API 说明：hmskin/inc/hmskin.h。

assets\wcmp 是小程序本身（和开发者工具里的工程一模一样，构建时拷到 exe 旁）：
  app.json                      程序：有哪几页、哪几页是 tab 页（tabBar.custom = 开发者自绘的栏）
  app.wxss                      全局样式
  custom-tab-bar\               开发者写的自定义 tab bar（一个组件）
  components\navigation-bar\   导航栏组件
  pages\parking, pages\mine,   lllclient 的真实页面（wxml / wxss / json + .sample.json 数据）：
  pages\market,              车位 / 集市两个 tab 页，mine，和从 mine 菜单进的三个「我的」页
  pages\my-parking, my-favorite, my-market,
  pages\about, settings, edit-profile,   从 mine 进的 about / settings（菜单项）、edit-profile（头像卡）；
  pages\complete-profile, index   登录流程里的两页——登记在 app.json 里，但 demo 的宿主没有走进去
                              的那条路（登录 / 资料不全），看它们用 tools\show_wcmp_index.cmd 等
  pages\community               占位页（「待开发…」，路线图 ⑨ 接真页面时替换文件即可）
  image\                        图片：车位卡片的三张车位插画 parking_1~3.png 和头像 avatar.png 是手绘的扁平 SVG
                                 （源文件在 tools\art\，同目录 render.sh 重渲；真实接入时 images[0] / 头像来自后端），
                                 default_parking / default_avatar / logo 是 lllclient 自己的
引擎直接读 wxml / wxss，不生成任何中间代码。

运行：直接双击 demo_wcmp\ARM64\Release\demo_wcmp.exe（build.cmd Release ARM64 之后）或
demo_wcmp\ARM64\Debug\demo_wcmp.exe（build.cmd Debug ARM64 之后）——每个工程输出到自己的目录，
和 demo\ARM64\...\demo.exe 一样是解决方案的产物。
tools\demo_wcmp.cmd 只是一个双击启动器（优先 Release、没有就用 Debug），不构建任何东西。

五步（main.cpp 里的五段）
------------------------
1. 启动：hm_lib_startup( &param, L"wcmp\\app.json", &pRoot )
   清单是程序的 app.json；入口页 = pages[0]（小程序规则），在这里建好。
   dpi = 96 × 比例（命令行第一个参数，默认 1 → 375×667 的窗口；传 2 是 dpi 192 的高分屏档）：
   页面里所有长度是逻辑 px，引擎按比例放大，字体和盒子一起跟着走。
2. 开窗：CreateWindow（375×667 逻辑 × 比例）→ hm_wndpropid_connect( pRoot, hWnd, 258 )
   → hm_lib_warm_render → ShowWindow。258 是启动参数里指定的「页面窗口」id。
3. 数据：hm_page_set_data( pRoot, "<页>.sample.json" 的内容 )   （= Page 的 data / setData，页面自己重渲染）
   hm_page_set_tab_bar_data( pRoot, L"{ \"selected\": 0 }" )  （= getTabBar().setData，tab 页 onShow 里做的事）
   hm_page_set_formatter( pRoot, L"joinLocation", fn, NULL )  （= <wxs> 里的函数：引擎不跑 wxs，宿主按名字登记，
                  绑定里的 utils.joinLocation( .. ) 就调到它；lllclient 的两个：joinLocation / formatDate）
   窗口存在之前调，首帧就带着数据和高亮。
4. 事件（监听器只接两种）：
   HMSKIN_EVENT_PAGE_EVENT：页面上每个被触发的处理函数名 + 该元素的 dataset（JSON）。
     switchTab  → hm_page_show( pRoot, dataset 里的 path )：第一次到的页在这里建，之后只是切到前台
                  （tab 页常驻：数据、滚动位置、焦点都在）；然后像 onShow 一样交 selected 和数据。
     onMenuTap  → mine 的菜单项：dataset 里的 item.path 就是要开的页（ 我的车位 / 我的收藏 / 我的集市，
                  页面脚本里是 wx.navigateTo）→ 同样 hm_page_show；这些页没有 tab bar，不交 selected。
     onEditProfile → mine 的头像卡（ 页面脚本里是 wx.navigateTo）→ edit-profile（ 它的手机弹窗和保存条
                  都写position: fixed，保存条声明在弹窗之后：靠 z-index 压在遮罩下）。
     back       → 三个「我的」页顶上 weui 导航栏的返回箭头（ 组件脚本里是 wx.navigateBack）→ 回 mine。
     onTypeChange → 宿主按类型挑出列表，hm_page_set_data 交回去（= setData），页面自己重渲染。
     toggleAgreement → index 的协议勾选框：宿主翻自己的布尔值，hm_page_set_data({ agreedToTerms })，勾出现 / 消失。
     showQrcode / hideQrcode、onDeleteAccount / onCancelDelete、onPhoneTap / onClosePhoneModal、
     onWechatLogin / onSkipPhoneVerify / onConfirmPhoneVerify → 弹窗的开关：页面脚本里是 setData 一个标志，
                  这里同样 hm_page_set_data( { showXxxModal: true / false } )，遮罩和弹窗按 z-index 画出来。
     其它处理函数 → 这里只 OutputDebugString；宿主自己的页面跳转写在这一点。
   HMSKIN_EVENT_PAGE_INPUT：<input> 得到 / 失去焦点。输入由宿主提供：把一个无边框 EDIT 挪到
     输入框的矩形上（字体 = 通知里的字号 × 比例，底色 = 页面在它下面画的颜色），
     打字经 hm_page_input_text 喂回（触发 bindinput），回车 hm_page_input_confirm（bindconfirm）。
5. 退出：窗口销毁后 hm_lib_shutdown( pRoot )。

小程序概念 ↔ 宿主 API
-------------------
  Page( { data } ) / this.setData( {...} )     hm_page_set_data( pRoot, json )
  另一个不在前台的页的 setData                   hm_page_set_data_at( pRoot, "pages/x/x", json )
  wx.switchTab( { url } )                       hm_page_show( pRoot, "pages/x/x" )（"/pages/x/x" 也行）
  this.getTabBar().setData( { selected } )      hm_page_set_tab_bar_data( pRoot, json )
  bindtap="onXxx"                               HMSKIN_EVENT_PAGE_EVENT（处理函数名 + dataset，策略在宿主）
  <input> 的输入                                HMSKIN_EVENT_PAGE_INPUT + hm_page_input_text / hm_page_input_confirm
  wx.getWindowInfo / 设备信息                   hm_page_set_device( pRoot, json )（不传 = 桌面默认档）
  <wxs module="utils"> 里的函数                hm_page_set_formatter( pRoot, 名字, 函数, pUser )（引擎不跑 wxs，宿主登记）
  查页面里某个元素的位置                          hm_wcmp_query_rect( pRoot, L"class", n, &rc )
  页面常驻（tab 页切回状态都在）                  引擎默认：一次 hm_page_show 建页，之后只切前台
  页面栈（navigateTo / back）、app.js、生命周期   宿主策略，引擎不做（doc/WCMP.md §10）
