import { afterEach, beforeEach, describe, expect, it, vi } from 'vitest';

beforeEach(() => {
  localStorage.clear();
  vi.resetModules();
});
afterEach(() => { vi.restoreAllMocks(); });

async function firstStart(languages: string[]) {
  vi.spyOn(navigator, 'languages', 'get').mockReturnValue(languages);
  vi.spyOn(navigator, 'language', 'get').mockReturnValue(languages[0]);
  const { useBrowserStore } = await import('./browserStore');
  return useBrowserStore;
}

describe('language at the first start', () => {
  it('is the language of the system when eBrowser has it', async () => {
    expect((await firstStart(['de-DE', 'de', 'en-US', 'en'])).getState().settings.language).toBe('de');
  });

  it('is English otherwise', async () => {
    expect((await firstStart(['nl-NL'])).getState().settings.language).toBe('en');
  });

  it('is the chosen language later', async () => {
    (await firstStart(['de-DE'])).getState().updateSettings({ language: 'fr' });
    vi.resetModules();
    expect((await firstStart(['de-DE'])).getState().settings.language).toBe('fr');
  });
});
