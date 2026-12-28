import { afterEach, beforeEach, describe, expect, it, vi } from 'vitest';
import { act, fireEvent, render, screen, within } from '@testing-library/react';
import i18n from '@/i18n/config';
import SettingsPage from './SettingsPage';
import { useBrowserStore, type Settings } from '@/store/browserStore';

const initial = useBrowserStore.getState();
const settings = () => useBrowserStore.getState().settings;

/** Opens the page at a section, by the name in its sidebar. */
const open = (section: string) => {
  render(<SettingsPage />);
  fireEvent.click(within(screen.getByRole('navigation')).getByText(section));
};
/** The row of a setting: its label, its description and its control. */
const row = (label: string) => within(screen.getByText(label).parentElement!.parentElement!);
const choose = (label: string, value: string) =>
  fireEvent.change(row(label).getByRole('combobox'), { target: { value } });
const type = (label: string, value: string) =>
  fireEvent.change(row(label).getByRole('textbox'), { target: { value } });

beforeEach(() => {
  localStorage.clear();
  useBrowserStore.setState(initial, true);
  vi.spyOn(i18n, 'changeLanguage').mockResolvedValue(i18n.t);
});

afterEach(() => {
  vi.useRealTimers();
  vi.restoreAllMocks();
});

const SWITCHES: Array<[section: string, label: string, key: keyof Settings]> = [
  ['General', 'Show Bookmarks Bar', 'showBookmarksBar'],
  ['General', 'Show Status Bar', 'showStatusBar'],
  ['General', 'Spell Check', 'enableSpellCheck'],
  ['General', 'Autofill', 'enableAutoFill'],
  ['General', 'Password Manager', 'enablePasswordManager'],
  ['Appearance', 'Animations', 'enableAnimations'],
  ['Appearance', 'Show Tab Previews', 'showTabPreviews'],
  ['Privacy & Security', 'Block Trackers', 'blockTrackers'],
  ['Privacy & Security', 'Block Ads', 'blockAds'],
  ['Privacy & Security', 'HTTPS-Only Mode', 'enableHTTPSOnly'],
  ['Privacy & Security', 'DNS over HTTPS', 'enableDoH'],
  ['Privacy & Security', 'Anti-Fingerprinting', 'enableAntiFingerprint'],
  ['Privacy & Security', 'Global Privacy Control', 'enableGPC'],
  ['Privacy & Security', 'Do Not Track', 'enableDNT'],
  ['Privacy & Security', 'Block Popups', 'enablePopupBlocker'],
  ['Privacy & Security', 'Location Access', 'enableGeolocation'],
  ['Privacy & Security', 'Camera Access', 'enableCamera'],
  ['Privacy & Security', 'Microphone Access', 'enableMicrophone'],
  ['Search', 'Safe Search', 'enableSafeSearch'],
  ['Downloads', 'Ask for Location', 'askDownloadLocation'],
  ['Advanced', 'Hardware Acceleration', 'enableHardwareAcceleration'],
  ['Advanced', 'Prefetch', 'enablePrefetch'],
  ['Advanced', 'WebRTC', 'enableWebRTC'],
  ['Advanced', 'Developer Tools', 'enableDevTools'],
  ['Advanced', 'Extensions', 'enableExtensions'],
];

const CHOICES: Array<[section: string, label: string, key: keyof Settings, value: string]> = [
  ['General', 'New Tab Page', 'newTabPage', 'blank'],
  ['Appearance', 'Font Size', 'fontSize', 'large'],
  ['Appearance', 'Reader Mode Font', 'readerFontFamily', "'JetBrains Mono', monospace"],
  ['Appearance', 'Reader Background', 'readerBackground', 'sepia'],
  ['Privacy & Security', 'Cookie Policy', 'blockCookies', 'all'],
  ['Search', 'Default Search Engine', 'searchEngine', 'ecosia'],
  ['Advanced', 'User Agent', 'userAgent', 'firefox'],
];

describe('SettingsPage', () => {
  it.each(SWITCHES)('%s: "%s" switches only its own setting, both ways', (section, label, key) => {
    const before = settings();
    open(section);
    const control = () => row(label).getByRole('switch');
    expect(control()).toHaveAttribute('aria-checked', String(before[key]));

    fireEvent.click(control());
    expect(settings()).toEqual({ ...before, [key]: !before[key] });
    expect(control()).toHaveAttribute('aria-checked', String(!before[key]));

    fireEvent.click(control());
    expect(settings()).toEqual(before);
  });

  it.each(CHOICES)('%s: "%s" stores the chosen value', (section, label, key, value) => {
    const before = settings();
    expect(before[key]).not.toBe(value);
    open(section);
    choose(label, value);
    expect(settings()).toEqual({ ...before, [key]: value });
    expect(row(label).getByRole('combobox')).toHaveValue(value);
  });

  it('stores the default zoom as a number', () => {
    open('General');
    choose('Default Zoom', '125');
    expect(settings().defaultZoom).toBe(125);
  });

  it('stores the homepage and the download location as typed', () => {
    open('General');
    type('Homepage', 'https://example.org');
    fireEvent.click(within(screen.getByRole('navigation')).getByText('Downloads'));
    type('Download Location', '/tmp/files');
    expect(settings()).toMatchObject({ homepage: 'https://example.org', downloadPath: '/tmp/files' });
  });

  it('asks for a search URL only when the search engine is custom', () => {
    open('Search');
    expect(screen.queryByText('Custom Search URL')).toBeNull();
    choose('Default Search Engine', 'custom');
    type('Custom Search URL', 'https://example.org/?q=%s');
    expect(settings()).toMatchObject({ searchEngine: 'custom', customSearchUrl: 'https://example.org/?q=%s' });
  });

  it('keeps the proxy address when its type changes', () => {
    useBrowserStore.getState().updateSettings({ proxySettings: { type: 'http', host: 'proxy.example', port: 8080 } });
    open('Advanced');
    choose('Proxy', 'socks5');
    expect(settings().proxySettings).toEqual({ type: 'socks5', host: 'proxy.example', port: 8080 });
  });

  it('stores the theme', () => {
    open('Appearance');
    for (const theme of ['Dark', 'Light', 'System']) {
      fireEvent.click(row('Theme').getByText(theme));
      expect(settings().theme).toBe(theme.toLowerCase());
    }
  });

  it('changes the language of the interface, and only for the language setting', () => {
    open('Languages');
    choose('Interface Language', 'de');
    expect(settings().language).toBe('de');
    expect(vi.mocked(i18n.changeLanguage).mock.calls).toEqual([['de']]);

    fireEvent.click(within(screen.getByRole('navigation')).getByText('General'));
    fireEvent.click(row('Autofill').getByRole('switch'));
    expect(i18n.changeLanguage).toHaveBeenCalledTimes(1);
  });

  it('says that a change is saved, for two seconds', () => {
    vi.useFakeTimers();
    open('General');
    const notice = i18n.t('settings.saved');
    expect(screen.queryByText(notice)).toBeNull();
    fireEvent.click(row('Autofill').getByRole('switch'));
    expect(screen.getByText(notice)).toBeInTheDocument();
    act(() => { vi.advanceTimersByTime(1999); });
    expect(screen.getByText(notice)).toBeInTheDocument();
    act(() => { vi.advanceTimersByTime(1); });
    expect(screen.queryByText(notice)).toBeNull();
  });
});
