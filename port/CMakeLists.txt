# ===========================================================================
# MMD Setup Studio Viewer（前の名前 MikuDanceViewer）の Mac 移植の作業場（独立した CMake プロジェクト）
# ===========================================================================
# ルートの CMakeLists.txt は触らない。このプロジェクトはルートを
# add_subdirectory で取り込み（比較用の本物のコア）、その横に
# 「描画なしで動くコア」mds_sim を作る。
#
# ビルド（out/ci/build は他のセッションが使うので、必ず別フォルダで）:
#   conan install . --profile:all profiles/x64 -s compiler.cppstd=17 \
#       -s compiler.version=194 -s build_type=Release --build=never --lockfile="" \
#       --output-folder=out/port -c tools.cmake.cmaketoolchain:user_presets=""
#   cmake -S port -B out/port/build -G "Visual Studio 17 2022" -A x64 \
#       -DCMAKE_TOOLCHAIN_FILE=out/port/build/generators/conan_toolchain.cmake
#   cmake --build out/port/build --config Release --target sim_probe_ref sim_probe
# ===========================================================================
cmake_minimum_required(VERSION 3.21)
project(mds_port LANGUAGES C CXX)

set(MDS_ROOT ${CMAKE_CURRENT_SOURCE_DIR}/..)
cmake_path(NORMAL_PATH MDS_ROOT)

# 比較用：本物のコア（D3D9 / d3dx9_43 / Win32 をそのまま使う）。
# テスト群は要らないので切る。
set(BUILD_TESTING OFF CACHE BOOL "" FORCE)
add_subdirectory(${MDS_ROOT} mds)
find_package(BULLET275 REQUIRED) # ルート側の import はこのディレクトリから見えない

# ルートと同じコンパイル設定（ルートの add_compile_options はこのディレクトリに効かない）
if(MSVC)
    add_compile_options(/W3 /permissive- "$<$<COMPILE_LANGUAGE:CXX>:/utf-8>"
                        /wd4267 /wd4244 /wd4245 /Zc:alignedNew)
    add_compile_definitions(_CRT_SECURE_NO_WARNINGS)
    # Release でもデバッグ情報（.pdb）を作る。止まったときにどこで止まったかを読むため。
    # 実行ファイルの中身（最適化）は変わらない。配るときは .pdb を入れない。
    add_compile_options("$<$<CONFIG:Release>:/Zi>")
    add_link_options("$<$<CONFIG:Release>:/DEBUG>" "$<$<CONFIG:Release>:/OPT:REF>"
                     "$<$<CONFIG:Release>:/OPT:ICF>")
endif()

# ---------------------------------------------------------------------------
# mds_sim : 物理・ボーン・IK・モーション再生だけのコア
# ---------------------------------------------------------------------------
# 入れるのはモデル・物理・数学と、再生と物理を進める app の一部だけ。
# window/ render/ io/ mmdxshow/ mmeffect は入れない。そこへの参照は
# sim/stubs_*.cpp で受ける（何を受けているかが、そのまま切り離しの残り）。
set(MDS_SIM_CORE_SOURCES
    src/app/mmd_app.cpp
    src/app/globals.cpp
    src/app/app_ctor.cpp
    src/app/runtime_state.cpp
    src/app/app_defaults.cpp
    src/app/playback_catchup.cpp
    src/app/playback_state.cpp
    src/app/timeline_advance.cpp      # PlaybackPoseAdvance（再生中の姿勢更新）
    src/app/subsystem_init.cpp        # PhysicsSceneInit
    src/model/model_keyframe_edit.cpp # ResetDisplayKeyCursor ほか（VMD 読み込みが使う）
    src/main/charset_conv.cpp
    src/math/color_lerp.cpp
    src/math/math_runtime.cpp
    src/physics/physics_create.cpp
    src/physics/physics_frame.cpp
    src/physics/scene_create.cpp
    src/physics/scene_dispose.cpp
    src/model/model_init.cpp
    src/model/pose_trace.cpp
    src/model/path_resolve.cpp
    src/model/pmd_load.cpp
    src/model/pmx_load.cpp
    src/model/bone_transform.cpp
    src/model/bone_sort.cpp
    src/model/model_keyframe_advance.cpp
    src/model/model_frame_seek.cpp
    src/model/vmd_load.cpp
    src/model/track_apply.cpp
    src/model/key_registrars.cpp
    src/model/morph_apply.cpp
    src/model/model_skinning.cpp
    src/model/model_query_helpers.cpp
    src/model/model_dispose.cpp
    src/model/post_load_init.cpp
    src/model/global_key_registration.cpp
    src/io/vmd_save.cpp               # モーションの保存
)
list(TRANSFORM MDS_SIM_CORE_SOURCES PREPEND ${MDS_ROOT}/)

# コアの PMX・PMD・VMD の読み込みは、値を 1 つずつ _read で読む（本家と同じ）。1 回ごとに OS を
# 呼ぶので、キーの多いモーションでは数秒止まる。この 3 つのファイルにだけ差し替えのヘッダを先に
# 読ませ、ファイルをまとめて読んでから渡す（sim/core_read.cpp）。読む中身は同じ。コアは変えない。
if(MSVC)
    set_source_files_properties(
        ${MDS_ROOT}/src/model/pmd_load.cpp ${MDS_ROOT}/src/model/pmx_load.cpp ${MDS_ROOT}/src/model/vmd_load.cpp
        PROPERTIES COMPILE_OPTIONS "/FI${CMAKE_CURRENT_SOURCE_DIR}/sim/core_read_redirect.hpp")
else()
    set_source_files_properties(
        ${MDS_ROOT}/src/model/pmd_load.cpp ${MDS_ROOT}/src/model/pmx_load.cpp ${MDS_ROOT}/src/model/vmd_load.cpp
        PROPERTIES COMPILE_OPTIONS "SHELL:-include ${CMAKE_CURRENT_SOURCE_DIR}/sim/core_read_redirect.hpp")
endif()
# SimSession が PMX の読み込みの中身を直すのにも使う（表示枠の補い）ので、どのビルドでも入れる。
set(MDS_CORE_READ_SOURCE sim/core_read.cpp)

# コンパイル済みのオブジェクトは 1 組だけ作り、D3DX の繋ぎ先だけ変えて 2 つのライブラリにする。
add_library(mds_sim_objs OBJECT
    ${MDS_SIM_CORE_SOURCES}
    sim/stubs_ui.cpp
    ${MDS_CORE_READ_SOURCE}
)
# sim/include を先に置いて、コアのヘッダを差し替えられるようにしておく
# （Mac で d3dx_dyn.hpp などを置き換えるための差し込み口）。
target_include_directories(mds_sim_objs PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/sim/include
    ${MDS_ROOT}/include
    ${CMAKE_BINARY_DIR}/mds/generated
    ${MDS_ROOT}/third_party/mmeffect/include)
target_link_libraries(mds_sim_objs PUBLIC BULLET275::BULLET275)
if(MSVC)
    target_compile_options(mds_sim_objs PRIVATE /openmp)
endif()
if(WIN32)
    target_link_libraries(mds_sim_objs PUBLIC user32 gdi32)
endif()

# mds_sim     : D3DX は本物（d3dx9_43.dll）。切り離しの検証用。
# mds_sim_own : D3DX の数学を自前の実装（sim/d3dx_math.cpp）に置き換えたもの。Mac 向けの形。
add_library(mds_sim STATIC $<TARGET_OBJECTS:mds_sim_objs>)
target_link_libraries(mds_sim PUBLIC mds_sim_objs D3DXRuntime)
add_library(mds_sim_own STATIC $<TARGET_OBJECTS:mds_sim_objs> sim/d3dx_math.cpp)
target_link_libraries(mds_sim_own PUBLIC mds_sim_objs)

# ---------------------------------------------------------------------------
# mds_sim_compat : Windows SDK と DirectX のヘッダを使わずにコンパイルする版
# ---------------------------------------------------------------------------
# sim/compat の差し替えヘッダ（Windows.h / d3d9.h / d3dx9.h …）を SDK より先に
# 見せる。Windows 上でも、Mac と同じく「SDK が無い」状態でコンパイルが通るかを
# 確かめられる（CRT と STL は MSVC のものを使う）。
add_library(mds_sim_compat STATIC
    ${MDS_SIM_CORE_SOURCES}
    sim/stubs_ui.cpp
    sim/d3dx_math.cpp
    sim/compat_impl.cpp
    ${MDS_CORE_READ_SOURCE}
)
target_include_directories(mds_sim_compat BEFORE PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/sim
    ${CMAKE_CURRENT_SOURCE_DIR}/sim/compat
    ${CMAKE_CURRENT_SOURCE_DIR}/sim/include
    ${MDS_ROOT}/include
    ${CMAKE_BINARY_DIR}/mds/generated)
target_compile_definitions(mds_sim_compat PUBLIC MDS_COMPAT=1 WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(mds_sim_compat PUBLIC BULLET275::BULLET275)

# ---------------------------------------------------------------------------
# sim_probe : PMX＋VMD を N フレーム進め、ボーン行列と剛体の位置を書き出す。
# 同じソースを本物のコア（sim_probe_ref）と mds_sim（sim_probe）の両方で作り、
# 出力を突き合わせる。
# ---------------------------------------------------------------------------
add_executable(sim_probe_ref probe/sim_probe.cpp)
target_include_directories(sim_probe_ref PRIVATE ${MDS_ROOT}/tests)
target_link_libraries(sim_probe_ref PRIVATE mikudancestudio_core MMEffect dsound winmm bcrypt)

add_executable(sim_probe probe/sim_probe.cpp)
target_include_directories(sim_probe PRIVATE ${MDS_ROOT}/tests)
target_link_libraries(sim_probe PRIVATE mds_sim winmm)
target_compile_definitions(sim_probe PRIVATE MDS_SIM_BUILD=1)

# 自前の D3DX 数学を本物と関数ごとに突き合わせる（Windows のみ）
add_executable(d3dx_math_test tests/d3dx_math_test.cpp sim/d3dx_math.cpp)
target_include_directories(d3dx_math_test PRIVATE sim ${MDS_ROOT}/third_party/mmeffect/include)
target_compile_definitions(d3dx_math_test PRIVATE MDS_D3DX_NO_ADAPTER=1)
target_link_libraries(d3dx_math_test PRIVATE D3DXRuntime)

add_executable(sim_probe_own probe/sim_probe.cpp)
target_include_directories(sim_probe_own PRIVATE ${MDS_ROOT}/tests)
target_link_libraries(sim_probe_own PRIVATE mds_sim_own winmm)
target_compile_definitions(sim_probe_own PRIVATE MDS_SIM_BUILD=1)

# SDK なしの版の検証用。リンクするのは CRT・STL・Bullet と kernel32（文字コード変換）だけ。
add_executable(sim_probe_compat probe/sim_probe.cpp)
target_link_libraries(sim_probe_compat PRIVATE mds_sim_compat)
target_compile_definitions(sim_probe_compat PRIVATE MDS_SIM_BUILD=1)

# ---------------------------------------------------------------------------
# mds_viewer_min : SDL3＋SDL_GPU＋Dear ImGui の最小の窓
# ---------------------------------------------------------------------------
# 依存ライブラリは MikuDanceStudio/tools に展開したものを使う（README）。
# 無ければこの部分は作らない。
set(MDS_VIEWER_DEPS "${MDS_ROOT}/../tools" CACHE PATH "SDL3 と Dear ImGui を展開したフォルダ")
set(MDS_SDL3_DIR "${MDS_VIEWER_DEPS}/sdl3/SDL3-3.4.20")
set(MDS_IMGUI_DIR "${MDS_VIEWER_DEPS}/imgui/imgui-1.93.0-docking")
if(EXISTS "${MDS_SDL3_DIR}/cmake/SDL3Config.cmake" AND EXISTS "${MDS_IMGUI_DIR}/imgui.cpp"
   AND EXISTS "${MDS_VIEWER_DEPS}/stb/stb_image.h")
    find_package(SDL3 REQUIRED CONFIG PATHS "${MDS_SDL3_DIR}/cmake" NO_DEFAULT_PATH)

    # SimSession: コアを「読む・進める・頂点をもらう」だけで使う窓口。
    # コアと差し替えヘッダは PRIVATE にして、使う側には sim_session.hpp だけを見せる。
    # 人型のモーション（BVH ほか）を PMX の骨に合わせて VMD のキーにする
    add_library(mds_motion STATIC motion/bvh_reader.cpp motion/humanoid_names.cpp
                                  motion/retarget.cpp motion/vmd_writer.cpp
                                  motion/vrma_reader.cpp motion/json_lite.cpp
                                  motion/fbx_reader.cpp motion/anim_reader.cpp
                                  ${MDS_VIEWER_DEPS}/ufbx-0.23.1/ufbx.c) # FBX の読み込み（MIT）
    target_include_directories(mds_motion PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/motion)
    target_include_directories(mds_motion PRIVATE ${MDS_VIEWER_DEPS}/ufbx-0.23.1)
    add_library(mds_session STATIC sim/sim_session.cpp sim/pmx_check.cpp sim/vmd_check.cpp
                                   ${MDS_ROOT}/src/main/viewer_clash.cpp) # 干渉の判定（Win32 版と共用）
    target_link_libraries(mds_session PRIVATE mds_sim_compat)
    target_link_libraries(mds_session PRIVATE mds_motion) # .bvh などを VMD のキーにして読む
    target_include_directories(mds_session INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/sim)

    add_library(mds_imgui STATIC
        ${MDS_IMGUI_DIR}/imgui.cpp
        ${MDS_IMGUI_DIR}/imgui_draw.cpp
        ${MDS_IMGUI_DIR}/imgui_tables.cpp
        ${MDS_IMGUI_DIR}/imgui_widgets.cpp
        ${MDS_IMGUI_DIR}/backends/imgui_impl_sdl3.cpp
        ${MDS_IMGUI_DIR}/backends/imgui_impl_sdlgpu3.cpp)
    target_include_directories(mds_imgui PUBLIC ${MDS_IMGUI_DIR} ${MDS_IMGUI_DIR}/backends)
    target_link_libraries(mds_imgui PUBLIC SDL3::SDL3)
    if(MSVC)
        # MSVC 14.44 の /O2（SSA 最適化）は ImDrawList::_AddRectTinyRounding を取り違えてコンパイルし、
        # 太い縁で丸みが小さいとき（受け皿の縁 5 px・丸み 3.5〜5.5 px など）角どうしを結ぶ大きな三角形で
        # 中を塗ってしまう。このファイルだけ SSA 最適化を切る（ほかの最適化はそのまま）。
        # 効いているかは imgui_border_test で見る。clang（Mac・zig）では起きない。
        set_source_files_properties(${MDS_IMGUI_DIR}/imgui_draw.cpp PROPERTIES COMPILE_OPTIONS "/d2SSAOptimizer-")
    endif()

    set(MDS_VIEWER_SOURCES viewer/main.cpp viewer/texture_cache.cpp viewer/image_decode.cpp
                           viewer/ui_theme.cpp viewer/ui_glyph.cpp viewer/card_dock.cpp viewer/dock_layout.cpp
                           viewer/file_watch.cpp viewer/view_tools.cpp
                           viewer/vmd_list.cpp viewer/bone_filter.cpp
                           viewer/bone_gizmo.cpp viewer/ortho_grid.cpp
                           viewer/hang_watch.cpp viewer/palette.cpp viewer/theme_store.cpp viewer/ui_settings.cpp
                           viewer/preferences.cpp viewer/shader_look.cpp viewer/pmx_names.cpp
                           viewer/fx_export.cpp viewer/light_rig.cpp viewer/shading_panel.cpp
                           viewer/eye_fit.cpp viewer/self_shadow.cpp viewer/ray_env.cpp viewer/ray_look.cpp viewer/material_view.cpp viewer/alt_look.cpp viewer/shared_image.cpp viewer/effect_paths.cpp
                           viewer/shift_jis.cpp viewer/pmm_writer.cpp viewer/ray_pmm.cpp
                           viewer/value_text.cpp viewer/look_clip.cpp viewer/value_edit.cpp viewer/hint_ramp.cpp viewer/hint_editor.cpp
                           viewer/toggle_stroke.cpp)
    # 確かめる用（コンソールつき。標準出力に結果を書く）
    add_executable(mds_viewer_min ${MDS_VIEWER_SOURCES})
    if(WIN32)
        target_link_libraries(mds_viewer_min PRIVATE dbghelp) # 止まったときの場所を引く
    endif()
    target_include_directories(mds_viewer_min PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/viewer
                                                      ${MDS_VIEWER_DEPS}/stb)
    target_link_libraries(mds_viewer_min PRIVATE mds_session mds_imgui SDL3::SDL3)

    # SimSession の操作（巻き戻し・IK・ボーンの値）を実際のモデルで確かめる
    add_executable(sim_session_test tests/sim_session_test.cpp)
    target_link_libraries(sim_session_test PRIVATE mds_session)

    # 選択のファイルと、ボーン・剛体の情報を確かめる
    add_executable(selection_test tests/selection_test.cpp)
    target_link_libraries(selection_test PRIVATE mds_session)

    # 壊れたファイルでの読み直しで落ちないかを確かめる
    add_executable(sim_reload_stress tests/sim_reload_stress.cpp)
    target_link_libraries(sim_reload_stress PRIVATE mds_session)

    # 読み込みの時間と、決まったフレームの姿勢を書き出す（読み込みの作りを変えたときの比較用）
    add_executable(load_timing tests/load_timing.cpp)
    target_link_libraries(load_timing PRIVATE mds_session)

    # コアの読み込みの _read を、まとめて読む版に差し替えたもの（sim/core_read.cpp）を確かめる
    add_executable(core_read_test tests/core_read_test.cpp sim/core_read.cpp)
    target_include_directories(core_read_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/sim)

    # 表示枠が 2 つに満たない PMX を読んで閉じても、メモリを壊さないか（sim/pmx_check.cpp の補い）
    add_executable(pmx_frames_test tests/pmx_frames_test.cpp)
    target_link_libraries(pmx_frames_test PRIVATE mds_session)

    # 読み直しを繰り返しても、メモリが増え続けないか（Windows のメモリの数え方を使う）
    if(WIN32)
        add_executable(reload_memory_test tests/reload_memory_test.cpp)
        target_link_libraries(reload_memory_test PRIVATE mds_session psapi)
    endif()

    # 押したまま引いて入り切りを続けて替える（材質の目の印など）
    add_executable(toggle_stroke_test tests/toggle_stroke_test.cpp viewer/toggle_stroke.cpp)
    target_include_directories(toggle_stroke_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/viewer)

    # VMD をコアに渡す前の検査（壊れた数で落ちる・止まるのを防ぐ）
    add_executable(vmd_check_test tests/vmd_check_test.cpp sim/vmd_check.cpp)
    target_include_directories(vmd_check_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/sim)

    # 人型のモーションのテスト
    add_executable(humanoid_motion_test tests/humanoid_motion_test.cpp)
    target_link_libraries(humanoid_motion_test PRIVATE mds_motion)
    # 実際の PMX に BVH を読ませて、コアの姿勢で確かめる（引数: model.pmx）
    add_executable(humanoid_session_test tests/humanoid_session_test.cpp)
    target_link_libraries(humanoid_session_test PRIVATE mds_session)

    # VMD の一覧と概要の読み取りを確かめる
    add_executable(vmd_list_test tests/vmd_list_test.cpp viewer/vmd_list.cpp)
    target_include_directories(vmd_list_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/viewer)
    target_link_libraries(vmd_list_test PRIVATE SDL3::SDL3)
    if(WIN32)
        add_custom_command(TARGET vmd_list_test POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                    $<TARGET_FILE:SDL3::SDL3> $<TARGET_FILE_DIR:vmd_list_test>)
    endif()

    # 配色の表・色の作り方・保存と読み込みを確かめる
    add_executable(palette_test tests/palette_test.cpp viewer/palette.cpp)
    target_include_directories(palette_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/viewer)
    target_link_libraries(palette_test PRIVATE SDL3::SDL3)
    if(WIN32)
        add_custom_command(TARGET palette_test POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                    $<TARGET_FILE:SDL3::SDL3> $<TARGET_FILE_DIR:palette_test>)
    endif()

    # ユーザーの配色の一覧と、UI の設定（大きさ・文字など）を確かめる
    add_executable(theme_store_test tests/theme_store_test.cpp viewer/theme_store.cpp viewer/palette.cpp)
    target_include_directories(theme_store_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/viewer)
    target_link_libraries(theme_store_test PRIVATE SDL3::SDL3)
    add_executable(ui_settings_test tests/ui_settings_test.cpp viewer/ui_settings.cpp)
    target_include_directories(ui_settings_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/viewer)
    target_link_libraries(ui_settings_test PRIVATE SDL3::SDL3)

    # 見た目の調整（look.txt）の読み書きを確かめる。引数に tests/look_sample.txt を渡す
    add_executable(shader_look_test tests/shader_look_test.cpp viewer/shader_look.cpp viewer/eye_fit.cpp)
    target_include_directories(shader_look_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/viewer)

    # AlternativeFull モードの設定と書き出しを確かめる
    add_executable(alt_look_test tests/alt_look_test.cpp viewer/alt_look.cpp viewer/fx_export.cpp viewer/shader_look.cpp)
    target_include_directories(alt_look_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/viewer)
    target_link_libraries(alt_look_test PRIVATE SDL3::SDL3)

    # PMM（MMD の場面）の書き出しを確かめる
    add_executable(pmm_writer_test tests/pmm_writer_test.cpp viewer/pmm_writer.cpp viewer/shift_jis.cpp viewer/pmx_names.cpp
                                   viewer/ray_pmm.cpp viewer/ray_look.cpp viewer/fx_export.cpp viewer/shader_look.cpp)
    target_include_directories(pmm_writer_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/viewer)
    target_link_libraries(pmm_writer_test PRIVATE SDL3::SDL3)

    # エフェクトの場所の設定と、どの場所を使うかを確かめる
    add_executable(effect_paths_test tests/effect_paths_test.cpp viewer/effect_paths.cpp)
    target_include_directories(effect_paths_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/viewer)

    # モードをまたいで同じ意味の画像欄の対応を確かめる
    add_executable(shared_image_test tests/shared_image_test.cpp viewer/shared_image.cpp viewer/alt_look.cpp
                                     viewer/ray_look.cpp viewer/fx_export.cpp viewer/shader_look.cpp)
    target_include_directories(shared_image_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/viewer)
    target_link_libraries(shared_image_test PRIVATE SDL3::SDL3)

    # 項目のコピー・貼り付けの文字を確かめる
    add_executable(value_text_test tests/value_text_test.cpp viewer/value_text.cpp viewer/look_clip.cpp viewer/alt_look.cpp
                                   viewer/ray_look.cpp viewer/fx_export.cpp viewer/shader_look.cpp)
    target_include_directories(value_text_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/viewer)
    target_link_libraries(value_text_test PRIVATE SDL3::SDL3)

    # 材質の表示・非表示の決まりを確かめる
    add_executable(material_view_test tests/material_view_test.cpp viewer/material_view.cpp)
    target_include_directories(material_view_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/viewer)

    # 照明の向きの決まりを確かめる
    add_executable(light_rig_test tests/light_rig_test.cpp viewer/light_rig.cpp)
    target_include_directories(light_rig_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/viewer)

    # セルフシャドウの設定と影の行列を確かめる
    add_executable(self_shadow_test tests/self_shadow_test.cpp viewer/self_shadow.cpp)
    target_include_directories(self_shadow_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/viewer)

    # .emd と .fx の書き出し（tools/fx_export_parity.py でアドオンと突き合わせる）
    add_executable(fx_export_tool tests/fx_export_tool.cpp viewer/fx_export.cpp viewer/shader_look.cpp)
    target_include_directories(fx_export_tool PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/viewer)
    target_link_libraries(fx_export_tool PRIVATE SDL3::SDL3)

    # PMX の材質名の読み取りを確かめる
    add_executable(pmx_names_test tests/pmx_names_test.cpp viewer/pmx_names.cpp)
    target_include_directories(pmx_names_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/viewer)

    # ImGui の太い縁が、縁の帯の中だけを塗るか（MSVC の最適化の取り違えを見張る）
    add_executable(imgui_border_test tests/imgui_border_test.cpp)
    target_link_libraries(imgui_border_test PRIVATE mds_imgui)

    # ファイルの見張りの決まりを確かめる（にせのファイルで）
    add_executable(file_watch_test tests/file_watch_test.cpp viewer/file_watch.cpp)
    target_include_directories(file_watch_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/viewer)
    target_link_libraries(file_watch_test PRIVATE SDL3::SDL3)
    if(WIN32)
        add_custom_command(TARGET file_watch_test POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                    $<TARGET_FILE:SDL3::SDL3> $<TARGET_FILE_DIR:file_watch_test>)
    endif()

    # カードの配置のデータの決まりを確かめる（画面は要らない）
    # 4 画面の方眼の決まりを確かめる
    add_executable(ortho_grid_test tests/ortho_grid_test.cpp viewer/ortho_grid.cpp)
    target_include_directories(ortho_grid_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/viewer)

    # ボーンの間引きの決まりを確かめる
    add_executable(bone_filter_test tests/bone_filter_test.cpp viewer/bone_filter.cpp)
    target_include_directories(bone_filter_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/viewer
                                                        ${CMAKE_CURRENT_SOURCE_DIR}/sim)

    add_executable(dock_layout_test tests/dock_layout_test.cpp viewer/dock_layout.cpp)
    target_include_directories(dock_layout_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/viewer)

    # 画像の読み込みだけを GPU なしで確かめる道具
    add_executable(texture_decode_test tests/texture_decode_test.cpp viewer/image_decode.cpp)
    # ray モードの設定の読み書きと、ray-mmd 用の材質 .fx の書き出し。
    add_executable(ray_look_test tests/ray_look_test.cpp viewer/ray_look.cpp viewer/fx_export.cpp viewer/shader_look.cpp)
    target_include_directories(ray_look_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/viewer)
    target_link_libraries(ray_look_test PRIVATE SDL3::SDL3)
    if(WIN32)
        add_custom_command(TARGET ray_look_test POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                    $<TARGET_FILE:SDL3::SDL3> $<TARGET_FILE_DIR:ray_look_test>)
    endif()
    # シェーディングヒントを作る部品を確かめる
    add_executable(hint_ramp_test tests/hint_ramp_test.cpp viewer/hint_ramp.cpp viewer/image_decode.cpp)
    target_include_directories(hint_ramp_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/viewer ${MDS_VIEWER_DEPS}/stb)
    target_link_libraries(hint_ramp_test PRIVATE SDL3::SDL3)
    if(WIN32)
        add_custom_command(TARGET hint_ramp_test POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                    $<TARGET_FILE:SDL3::SDL3> $<TARGET_FILE_DIR:hint_ramp_test>)
    endif()
    target_include_directories(texture_decode_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/viewer
                                                           ${MDS_VIEWER_DEPS}/stb)
    target_link_libraries(texture_decode_test PRIVATE SDL3::SDL3)
    if(WIN32)
        add_custom_command(TARGET texture_decode_test POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                    $<TARGET_FILE:SDL3::SDL3> $<TARGET_FILE_DIR:texture_decode_test>)
    endif()

    add_executable(ray_env_test tests/ray_env_test.cpp viewer/ray_env.cpp viewer/image_decode.cpp)
    target_include_directories(ray_env_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/viewer ${MDS_VIEWER_DEPS}/stb)
    target_link_libraries(ray_env_test PRIVATE SDL3::SDL3)
    if(WIN32)
        add_custom_command(TARGET ray_env_test POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                    $<TARGET_FILE:SDL3::SDL3> $<TARGET_FILE_DIR:ray_env_test>)
    endif()
    target_include_directories(texture_decode_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/viewer
                                                           ${MDS_VIEWER_DEPS}/stb)
    target_link_libraries(texture_decode_test PRIVATE SDL3::SDL3)
    if(WIN32)
        add_custom_command(TARGET texture_decode_test POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                    $<TARGET_FILE:SDL3::SDL3> $<TARGET_FILE_DIR:texture_decode_test>)
    endif()

    # Windows（D3D12）用のシェーダー: Windows SDK の dxc で HLSL → DXIL。
    # Mac（Metal）用は viewer/shaders/msl_gen.hpp（同じ HLSL から tools/gen_msl.py で作る）。
    if(WIN32)
        file(GLOB MDS_DXC_CANDIDATES "C:/Program Files (x86)/Windows Kits/10/bin/*/x64")
        list(SORT MDS_DXC_CANDIDATES ORDER DESCENDING)
        find_program(MDS_DXC dxc HINTS ${MDS_DXC_CANDIDATES} NO_DEFAULT_PATH)
        if(MDS_DXC)
            set(MDS_SHADER_OUT ${CMAKE_CURRENT_BINARY_DIR}/viewer_shaders)
            file(MAKE_DIRECTORY ${MDS_SHADER_OUT})
            file(GLOB MDS_SHADER_PARTS ${CMAKE_CURRENT_SOURCE_DIR}/viewer/shaders/gen/*.hlsli)
            # 「名前.段」の組。地面の影は頂点側を輪郭線と共用するのでピクセル側だけ。
            foreach(unit model.vert model.frag edge.vert edge.frag shadow.frag cast.vert cast.frag fake.vert fake.frag ray.frag sky.vert sky.frag
                         alt.frag alt_edge.vert alt_drop.frag alt_depth.frag alt_ao.frag alt_cast.vert alt_cast.frag wire.frag weight.vert weight.frag)
                string(REPLACE "." ";" parts ${unit})
                list(GET parts 0 shader)
                list(GET parts 1 stage)
                if(TRUE)
                    if(stage STREQUAL vert)
                        set(profile vs_6_0)
                    else()
                        set(profile ps_6_0)
                    endif()
                    set(header ${MDS_SHADER_OUT}/${shader}.${stage}.dxil.h)
                    add_custom_command(
                        OUTPUT ${header}
                        COMMAND ${MDS_DXC} -nologo -T ${profile} -E main
                                -Vn ${shader}_${stage}_dxil -Fh ${header}
                                ${CMAKE_CURRENT_SOURCE_DIR}/viewer/shaders/${shader}.${stage}.hlsl
                        DEPENDS viewer/shaders/${shader}.${stage}.hlsl ${MDS_SHADER_PARTS}
                        VERBATIM)
                    target_sources(mds_viewer_min PRIVATE ${header})
                endif()
            endforeach()
            target_include_directories(mds_viewer_min PRIVATE ${MDS_SHADER_OUT})
            target_compile_definitions(mds_viewer_min PRIVATE MDS_VIEWER_HAS_DXIL=1)
        else()
            message(WARNING "dxc が見つからない。mds_viewer_min は Windows で絵が出ない")
        endif()
    endif()
    # 共有のトゥーン toon00〜toon10 を隣の toon フォルダへ。本家から取り出した res/assets の画像は
    # 配れないので、port/tools/make_toon.py で作った自作の port/app/toon を使う。
    file(GLOB MDS_TOON_IMAGES ${CMAKE_CURRENT_SOURCE_DIR}/app/toon/toon*.png)
    add_custom_command(TARGET mds_viewer_min POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory $<TARGET_FILE_DIR:mds_viewer_min>/toon
        COMMAND ${CMAKE_COMMAND} -E copy_if_different ${MDS_TOON_IMAGES}
                $<TARGET_FILE_DIR:mds_viewer_min>/toon)
    if(WIN32)
        # SDL3.dll を実行ファイルの隣へ
        add_custom_command(TARGET mds_viewer_min POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                    $<TARGET_FILE:SDL3::SDL3> $<TARGET_FILE_DIR:mds_viewer_min>)
    endif()

    # 配る用のアプリ（Windows）: 中身は mds_viewer_min と同じで、コンソールの窓を出さず、
    # アイコンと版の情報を持つ。名前は MMDSetupStudioViewer.exe（Win32 版の MikuDanceViewer.exe と
    # 取り違えないため）。配るフォルダは tools/package_windows.py で作る。
    if(WIN32 AND TARGET mds_viewer_min)
        add_executable(mds_viewer_app WIN32 ${MDS_VIEWER_SOURCES} app/MMDSetupStudioViewer.rc)
        set_target_properties(mds_viewer_app PROPERTIES OUTPUT_NAME MMDSetupStudioViewer
                              RUNTIME_OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/app)
        target_include_directories(mds_viewer_app PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/viewer
                                                          ${MDS_VIEWER_DEPS}/stb)
        target_link_libraries(mds_viewer_app PRIVATE mds_session mds_imgui SDL3::SDL3 dbghelp)
        if(MSVC)
            # exe に、ビルドした場所（PDB の絶対の場所）を書かない
            target_link_options(mds_viewer_app PRIVATE /PDBALTPATH:%_PDB%)
        endif()
        if(MDS_DXC)
            # シェーダーの見出し（dxc の出力）は mds_viewer_min のほうで作る
            add_dependencies(mds_viewer_app mds_viewer_min)
            target_include_directories(mds_viewer_app PRIVATE ${MDS_SHADER_OUT})
            target_compile_definitions(mds_viewer_app PRIVATE MDS_VIEWER_HAS_DXIL=1)
        endif()
        add_custom_command(TARGET mds_viewer_app POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E make_directory $<TARGET_FILE_DIR:mds_viewer_app>/toon
            COMMAND ${CMAKE_COMMAND} -E copy_if_different ${MDS_TOON_IMAGES}
                    $<TARGET_FILE_DIR:mds_viewer_app>/toon
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                    $<TARGET_FILE:SDL3::SDL3> $<TARGET_FILE_DIR:mds_viewer_app>)
    endif()
else()
    message(STATUS "SDL3 / Dear ImGui が ${MDS_VIEWER_DEPS} に無いので mds_viewer_min は作らない")
endif()
