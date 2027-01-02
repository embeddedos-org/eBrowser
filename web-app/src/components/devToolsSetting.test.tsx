import { beforeEach, describe, expect, it, vi } from 'vitest';
import { act, render, screen } from '@testing-library/react';
import '@/i18n/config';
import BrowserShell from './BrowserShell';
import { useBrowserStore } from '@/store/browserStore';
import BrowserMenu from './BrowserMenu';
import CommandPalette from './CommandPalette';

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

const panel = () => screen.queryByPlaceholderText('Enter JavaScript expression...');

describe('Developer Tools setting', () => {
  it('keeps the panel closed when it is off', () => {
    store().updateSettings({ enableDevTools: false });
    render(<BrowserShell />);
    act(() => store().toggleDevTools());
    expect(panel()).toBeNull();
  });

  it('removes the entries from the menu and the command palette when it is off', () => {
    render(<><BrowserMenu onClose={vi.fn()} /><CommandPalette /></>);
    expect(screen.getAllByText('F12')).toHaveLength(2);
    act(() => store().updateSettings({ enableDevTools: false }));
    expect(screen.queryByText('F12')).toBeNull();
  });

  it('opens the panel when it is on', () => {
    render(<BrowserShell />);
    act(() => store().toggleDevTools());
    expect(panel()).toBeInTheDocument();
  });
});
