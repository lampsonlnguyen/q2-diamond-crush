check-lang:
	python3 tools/langpack.py check
	cc -std=gnu11 -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined -Isrc tests/lang_check.c src/q2_lang.c -o /tmp/q2-diamond-crush-lang-check
	/tmp/q2-diamond-crush-lang-check lang
check: check-lang build/menu_font.h
	cc -Wall -Wextra -Werror -Isrc tests/ro_test.c src/ro.c -o /tmp/q2-diamond-crush-ro-test
	/tmp/q2-diamond-crush-ro-test
	cc -Wall -Wextra -Werror -Isrc tests/bejeweled_test.c src/ro.c -o /tmp/q2-diamond-crush-palette-test
	/tmp/q2-diamond-crush-palette-test
	cc -std=c11 -Wall -Wextra -Werror -Isrc tests/game_test.c src/game.c -o /tmp/q2-diamond-crush-game-test
	/tmp/q2-diamond-crush-game-test
	cc -std=c11 -Wall -Wextra -Werror -Isrc tests/mode_test.c src/mode.c src/game.c -o /tmp/q2-diamond-crush-mode-test
	/tmp/q2-diamond-crush-mode-test
	cc -std=c11 -Wall -Wextra -Werror -Isrc tests/animation_test.c src/game.c -o /tmp/q2-diamond-crush-animation-test
	/tmp/q2-diamond-crush-animation-test
	cc -std=c11 -Wall -Wextra -Werror -Isrc tests/save_test.c src/save.c src/mode.c src/game.c -o /tmp/q2-diamond-crush-save-test
	/tmp/q2-diamond-crush-save-test
	cc -std=c11 -Wall -Wextra -Werror -Isrc tests/title_test.c src/title.c -o /tmp/q2-diamond-crush-title-test
	/tmp/q2-diamond-crush-title-test
	cc -Wall -Wextra -Werror -Isrc tests/menu_test.c src/menu.c src/say.c src/q2_lang.c -o /tmp/q2-diamond-crush-menu-test
	/tmp/q2-diamond-crush-menu-test
	cc -std=c11 -Wall -Wextra -Werror -Isrc tests/board_input_test.c src/board_input.c -o /tmp/q2-diamond-crush-input-test
	/tmp/q2-diamond-crush-input-test
	cc -std=c11 -Wall -Wextra -Werror -Isrc tests/tutorial_test.c src/tutorial.c src/mode.c src/game.c -o /tmp/q2-diamond-crush-tutorial-test
	/tmp/q2-diamond-crush-tutorial-test
	cc -std=c11 -Wall -Wextra -Werror -Isrc tests/gem_atlas_test.c src/gem_atlas.c -o /tmp/q2-diamond-crush-gem-atlas-test
	/tmp/q2-diamond-crush-gem-atlas-test
	cc -O2 -std=c11 -Wall -Wextra -Werror -Isrc tests/gem_render_test.c src/gem_render.c src/gem_atlas.c -o /tmp/q2-diamond-crush-gem-render-test
	/tmp/q2-diamond-crush-gem-render-test
	cc -std=c11 -Wall -Wextra -Werror -Isrc tests/hud_test.c src/hud.c src/gem_atlas.c -o /tmp/q2-diamond-crush-hud-test
	/tmp/q2-diamond-crush-hud-test
	cc -O2 -std=c11 -Wall -Wextra -Werror -Isrc tests/session_stress_test.c src/mode.c src/game.c -o /tmp/q2-diamond-crush-session-stress-test
	/tmp/q2-diamond-crush-session-stress-test
	cc -std=c11 -Wall -Wextra -Werror -Isrc tests/cues_test.c src/cues.c -o /tmp/q2-diamond-crush-cues-test
	/tmp/q2-diamond-crush-cues-test
	cc -std=c11 -Wall -Wextra -Werror -Isrc tests/original_test.c src/original.c src/ro.c -o /tmp/q2-diamond-crush-original-test
	/tmp/q2-diamond-crush-original-test
	cc -O2 -std=c11 -Wall -Wextra -Werror -Isrc tests/panel_test.c src/panel.c -o /tmp/q2-diamond-crush-panel-test
	/tmp/q2-diamond-crush-panel-test
	cc -std=c11 -Wall -Wextra -Werror -Isrc tests/idle_redraw_test.c src/idle_redraw.c -o /tmp/q2-diamond-crush-idle-test
	/tmp/q2-diamond-crush-idle-test
	cc -std=c11 -Wall -Wextra -Werror -Isrc tests/pcm_test.c src/pcm.c -o /tmp/q2-diamond-crush-pcm-test
	/tmp/q2-diamond-crush-pcm-test
	cc -std=c11 -Wall -Wextra -Werror -Isrc tests/pcm_stream_test.c src/pcm_stream.c src/pcm.c -o /tmp/q2-diamond-crush-stream-test
	/tmp/q2-diamond-crush-stream-test
	cc -std=c11 -Wall -Wextra -Werror -Isrc tests/board_layout_test.c src/board_layout.c src/gem_atlas.c -o /tmp/q2-diamond-crush-layout-test
	/tmp/q2-diamond-crush-layout-test
	cc -std=c11 -Wall -Wextra -Werror -Isrc tests/anim_clock_test.c src/anim_clock.c -o /tmp/q2-diamond-crush-clock-test
	/tmp/q2-diamond-crush-clock-test
	cc -std=c11 -Wall -Wextra -Werror -Isrc tests/card_controls_test.c src/card_controls.c -o /tmp/q2-diamond-crush-controls-test
	/tmp/q2-diamond-crush-controls-test
	cc -std=c11 -Wall -Wextra -Werror -Isrc tests/audio_route_test.c src/audio_route.c src/card_controls.c -o /tmp/q2-diamond-crush-route-test
	/tmp/q2-diamond-crush-route-test
	cc -std=c11 -Wall -Wextra -Werror -Isrc tests/memory_stats_test.c src/memory_stats.c -o /tmp/q2-diamond-crush-memory-test
	/tmp/q2-diamond-crush-memory-test
	cc -std=gnu11 -Wall -Wextra -Werror -Isrc tests/pad_input_test.c src/pad_input.c -o /tmp/q2-diamond-crush-pad-test
	/tmp/q2-diamond-crush-pad-test
preview: build/menu_font.h
	mkdir -p build
	cc -Wall -Wextra -Werror -Isrc tools/plane-preview.c src/ro.c -o build/plane-preview
	cc -Wall -Wextra -Werror -Isrc tools/sprite-preview.c src/ro.c -o build/sprite-preview
	cc -Wall -Wextra -Werror -Isrc tools/title-preview.c src/title.c -o build/title-preview
.PHONY: check check-lang preview

CC ?= cc
APP_SRC = src/q2.c src/gfx.c src/zip.c src/ro.c src/game.c src/board_view.c src/mode.c src/sound.c src/cues.c src/save.c src/title.c src/menu.c src/original.c src/board_input.c src/tutorial.c src/gem_atlas.c src/gem_render.c src/hud.c src/idle_redraw.c src/panel.c src/pcm.c src/pcm_stream.c src/board_layout.c src/anim_clock.c src/card_controls.c src/audio_route.c src/memory_stats.c src/pad_input.c src/say.c src/q2_lang.c
app: build/menu_font.h build/builtin_gems.h
	mkdir -p build
	$(CC) $(CPPFLAGS) $(CFLAGS) -std=gnu11 -O2 -Wall -Wextra -Isrc $(APP_SRC) $(LDFLAGS) -o build/q2-diamond-crush $(LDLIBS) -lm -pthread -l:libasound.so.2
.PHONY: app board-preview

board-preview: build/menu_font.h build/builtin_gems.h
	mkdir -p build
	$(CC) -DDC_HOST_PREVIEW -std=gnu11 -O2 -Wall -Wextra -Isrc tools/board-preview.c $(filter-out src/q2.c src/sound.c,$(APP_SRC)) -lm -o build/board-preview

build/menu_font.h: tools/menu_font.py
	python3 tools/menu_font.py $@

build/builtin_gems.h: tools/embed_gems.py card/gems-cc0.dct
	python3 tools/embed_gems.py card/gems-cc0.dct $@

.PHONY: session-driver
session-driver: build/menu_font.h build/builtin_gems.h
	mkdir -p build
	$(CC) -std=gnu11 -O2 -Wall -Wextra -Werror -Isrc tools/session-driver.c $(filter-out src/q2.c src/sound.c,$(APP_SRC)) -lm -o build/session-driver

.PHONY: session-sanitize
session-sanitize: build/menu_font.h build/builtin_gems.h
	mkdir -p build
	clang -std=gnu11 -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=undefined -Isrc tools/session-driver.c $(filter-out src/q2.c src/sound.c,$(APP_SRC)) -lm -o build/session-driver-sanitize
