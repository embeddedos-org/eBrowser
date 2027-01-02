import { beforeEach, describe, expect, it } from 'vitest';
import { useBrowserStore } from './browserStore';

const initial = useBrowserStore.getState();
const store = () => useBrowserStore.getState();

beforeEach(() => {
  localStorage.clear();
  useBrowserStore.setState(initial, true);
  store().setActiveTab(store().tabs[0].id);
});

describe('custom search engine without a search URL', () => {
  it('falls back to the default engine', () => {
    const google = store().getSearchUrl('hello world');
    store().updateSettings({ searchEngine: 'custom' });
    expect(store().getSearchUrl('hello world')).toBe(google);
    store().updateSettings({ customSearchUrl: '  ' });
    expect(store().getSearchUrl('hello world')).toBe(google);
  });
});
