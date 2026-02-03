#include <stdio.h>
#include <SDL3/SDL.h>
#include <stdbool.h>

#define WINDOW_WIDTH 800
#define WINDOW_HEIGHT 600

#define COLOR_RED ((SDL_Color){0xFF, 0x00, 0x00, 0xFF})
#define COLOR_CYAN ((SDL_Color){0x00, 0xFF, 0xFF, 0xFF})

typedef struct {
	float x, y, z;
} V3f;

bool running;
SDL_Window *window;
SDL_Surface *surface;

static inline void set_pixel(int x, int y, SDL_Color color) {
	SDL_WriteSurfacePixel(surface, x, y,
		color.r, color.g, color.b, color.a);
	// *(uint32_t *)(surface->pixels + x * 4 + y * surface->pitch) = color;
}

static void screen_draw_dot(int cx, int cy, int rad, SDL_Color color) {
	for (int y = SDL_clamp(cy - rad, 0, WINDOW_HEIGHT);
			y < SDL_clamp(cy + rad, 0, WINDOW_HEIGHT); ++y) {
		for (int x = SDL_clamp(cx - rad, 0, WINDOW_WIDTH);
				x < SDL_clamp(cx + rad, 0, WINDOW_WIDTH);
				++x) {
			int dx = cx - x;
			int dy = cy - y;
			if ((dx * dx + dy * dy) <= (rad * rad)) {
				set_pixel(x, y, color);
			}
		}
	}
}

static inline SDL_FPoint project_3d(V3f point) {
	return (SDL_FPoint) {
		.x = point.x / point.z,
		.y = point.y / point.z,
	};
}

static inline V3f rotate_xz(V3f p, float angle) {
	float c = SDL_cos(angle);
	float s = SDL_sin(angle);
	return (V3f) {
		p.x * c - p.y * s,
		p.x * s + p.y * s,
		p.z,
	};
}

static inline SDL_FPoint to_unit_map(SDL_FPoint p) {
	return (SDL_FPoint) {
		.x = p.x / WINDOW_WIDTH * 2 - 1,
		.y = p.y / WINDOW_HEIGHT * 2 - 1,
	};
}

static inline SDL_FPoint from_unit_map(SDL_FPoint p) {
	return (SDL_FPoint) {
		.x = (p.x + 1.0) * WINDOW_WIDTH / 2.0,
		.y = (2 - (p.y + 1.0)) * WINDOW_HEIGHT / 2.0,
	};
}

int main(void) {
	if (!SDL_Init(SDL_INIT_VIDEO)) {
		SDL_Log("Error, can't init SDL: %s\n", SDL_GetError());
		return -1;
	}
	window = SDL_CreateWindow("3d", WINDOW_WIDTH, WINDOW_HEIGHT, 0);
	if (window == NULL) {
		SDL_Log("Error, can't create graphics output: %s\n",
			SDL_GetError());
		return -1;
	}
	surface = SDL_GetWindowSurface(window);
	if (surface == NULL) {
		SDL_Log("Error, can't get window surface: %s\n",
			SDL_GetError());
		return -1;
	}
	running = true;
	float time;
	while (running) {
		SDL_Event event;
		while (SDL_PollEvent(&event)) {
			switch (event.type) {
			case SDL_EVENT_QUIT: {
				running = false;
			} break;
			}
		}
		if (!running) break;
		if (SDL_MUSTLOCK(surface) && !SDL_LockSurface(surface)) {
			SDL_Log("Can't lock surface: %s\n",
				SDL_GetError());
			return -1;
		}
		if (surface->format != SDL_PIXELFORMAT_BGRX32) {
			SDL_Log("Surface is not BGRX: %x\n", surface->format);
			return -1;
		}
		for (int y = 0; y < surface->h; ++y) {
			for (int x = 0; x < surface->w; ++x) {
				set_pixel(x, y, COLOR_CYAN);
			}
		}
		time += 0.01;
		V3f p1 = (V3f) {
			0.5,
			-0.1,
			1 + time,
		};
		SDL_FPoint proj1 = from_unit_map(project_3d(rotate_xz(p1, time)));
		SDL_Log("%f\n%f\n\n", proj1.x, proj1.y);
		screen_draw_dot(proj1.x, proj1.y, 15.0/p1.z, COLOR_RED);
		if (SDL_MUSTLOCK(surface)) SDL_UnlockSurface(surface);
		if (SDL_UpdateWindowSurface(window) < 0) {
			SDL_Log("Error on updating screen: %s\n",
				SDL_GetError());
			return -1;
		}
	}
	return 0;
}
