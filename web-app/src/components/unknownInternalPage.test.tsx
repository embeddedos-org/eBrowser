import { beforeEach, describe, expect, it, vi } from 'vitest';
import { render, screen } from '@testing-library/react';
import '@/i18n/config';
import WebView from './WebView';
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

function Page() {
  return <WebView tab={useBrowserStore().getActiveTab()!} />;
}

describe('an internal address without a page', () => {
  it('shows an error instead of an empty frame', () => {
    store().navigateTo('ebrowser://setings');
    const { container } = render(<Page />);
    expect(screen.getByText('Page Not Found')).toBeInTheDocument();
    expect(screen.getByText('ebrowser://setings')).toBeInTheDocument();
    expect(container.querySelector('iframe')).toBeNull();
  });

  it('does not affect a blank page', () => {
    store().navigateTo('about:blank');
    render(<Page />);
    expect(screen.queryByText('Page Not Found')).toBeNull();
  });
});
