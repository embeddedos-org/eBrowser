import { beforeEach, describe, expect, it, vi } from 'vitest';
import { render } from '@testing-library/react';
import BrowserShell from './BrowserShell';
import { useBrowserStore } from '@/store/browserStore';

vi.mock('@/utils/database', () => ({
  bookmarkDB: {
    isBookmarked: vi.fn(async () => false),
    search: vi.fn(async () => []),
    getAll: vi.fn(async () => []),
    getByUrl: vi.fn(async () => undefined),
    add: vi.fn(async () => 1),
    update: vi.fn(async () => 1),
    delete: vi.fn(async () => undefined),
  },
  historyDB: {
    getRecent: vi.fn(async () => []),
    search: vi.fn(async () => []),
    add: vi.fn(async () => undefined),
    clear: vi.fn(async () => undefined),
    deleteEntry: vi.fn(async () => undefined),
  },
  downloadDB: { getAll: vi.fn(async () => []) },
  readingListDB: { getAll: vi.fn(async () => []), add: vi.fn(async () => 1) },
  passwordDB: { getAll: vi.fn(async () => []) },
  onDataChange: () => () => {},
}));

const initial = useBrowserStore.getState();
const store = () => useBrowserStore.getState();

beforeEach(() => {
  localStorage.clear();
  useBrowserStore.setState(initial, true);
  store().setActiveTab(store().tabs[0].id);
});

const zoom = () => store().getActiveTab()?.zoom;

describe('Default Zoom setting', () => {
  beforeEach(() => store().updateSettings({ defaultZoom: 150 }));

  it('is used for every new tab', () => {
    store().openTab('https://a.test/');
    expect(zoom()).toBe(150);
    store().openIncognito();
    expect(zoom()).toBe(150);
    store().closeAllTabs();
    expect(zoom()).toBe(150);
    store().closeTab(store().activeTabId!);
    expect(zoom()).toBe(150);
    store().reopenLastClosed();
    expect(zoom()).toBe(150);
  });

  it('is used for the first tab at start', () => {
    useBrowserStore.setState({ activeTabId: null });
    render(<BrowserShell />);
    expect(zoom()).toBe(150);
  });
});
