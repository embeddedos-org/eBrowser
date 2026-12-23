import { beforeEach, describe, expect, it, vi } from 'vitest';
import { act, render } from '@testing-library/react';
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

describe('zoom of a web page', () => {
  it('stays when the tab reloads or opens another page', () => {
    store().navigateTo('https://a.test/');
    store().updateTab(store().activeTabId!, { zoom: 200, status: 'complete' });
    const { container } = render(<Page />);
    const zoom = () => container.querySelector('iframe')!.style;
    expect(zoom().transform).toBe('scale(2)');
    act(() => store().reload());
    expect(zoom().transform).toBe('scale(2)');
    expect(zoom().width).toBe('50%');
    act(() => store().navigateTo('ebrowser://about'));
    act(() => store().navigateTo('https://b.test/'));
    expect(zoom().transform).toBe('scale(2)');
  });
});
