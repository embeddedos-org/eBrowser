import { beforeEach, describe, expect, it, vi } from 'vitest';

beforeEach(() => {
  localStorage.clear();
  vi.resetModules();
});

async function start(settings?: Record<string, unknown>) {
  if (settings) {
    const { useBrowserStore } = await import('./browserStore');
    useBrowserStore.getState().updateSettings(settings);
    vi.resetModules();
  }
  const { useBrowserStore } = await import('./browserStore');
  return useBrowserStore.getState();
}

describe('homepage at start', () => {
  it('opens the homepage from the settings', async () => {
    const state = await start({ homepage: 'example.com', theme: 'dark' });
    expect(state.tabs.map(t => t.url)).toEqual(['https://example.com/']);
    expect(state.settings.theme).toBe('dark');
  });

  it('opens the new tab page when no homepage was chosen', async () => {
    expect((await start()).tabs.map(t => t.url)).toEqual(['about:newtab']);
    expect((await start({ homepage: '' })).tabs.map(t => t.url)).toEqual(['about:newtab']);
  });
});
