import { beforeEach, describe, expect, it, vi } from 'vitest';
import { act, render, screen } from '@testing-library/react';
import '@/i18n/config';
import Toolbar from './Toolbar';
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

describe('connection label in the address bar', () => {
  it('does not warn about the pages of eBrowser', () => {
    render(<Toolbar />);
    expect(screen.queryByTitle('Connection is not secure')).toBeNull();
    expect(screen.getByTitle('Local page')).toBeInTheDocument();
  });

  it('still tells http and https apart', () => {
    render(<Toolbar />);
    act(() => store().navigateTo('http://a.test/'));
    expect(screen.getByTitle('Connection is not secure')).toBeInTheDocument();
    act(() => store().navigateTo('https://a.test/'));
    expect(screen.getByTitle('Connection is secure')).toBeInTheDocument();
  });
});
