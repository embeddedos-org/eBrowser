import { describe, it, expect } from 'vitest';
import { extractPageTitle } from './url';

describe('extractPageTitle HTML entity decoding', () => {
  it('decodes &amp; entity in title', () => {
    const html = '<html><head><title>A &amp; B</title></head></html>';
    expect(extractPageTitle(html)).toBe('A & B');
  });

  it('decodes numeric entities in title', () => {
    const html = '<title>It&#39;s a test</title>';
    expect(extractPageTitle(html)).toBe("It's a test");
  });

  it('decodes &lt; and &gt; entities', () => {
    const html = '<title>1 &lt; 2 &gt; 0</title>';
    expect(extractPageTitle(html)).toBe('1 < 2 > 0');
  });

  it('returns plain title unchanged', () => {
    const html = '<title>Hello World</title>';
    expect(extractPageTitle(html)).toBe('Hello World');
  });

  it('does not decode text produced by an earlier replacement', () => {
    // The page asked for the literal string "&#39;", not an apostrophe.
    expect(extractPageTitle('<title>&amp;#39;</title>')).toBe('&#39;');
    expect(extractPageTitle('<title>&amp;amp;</title>')).toBe('&amp;');
  });

  it('decodes supplementary code points as surrogate pairs', () => {
    expect(extractPageTitle('<title>&#128512;</title>')).toBe('\u{1F600}');
    expect(extractPageTitle('<title>&#x1F600;</title>')).toBe('\u{1F600}');
    expect([...extractPageTitle('<title>&#128512;</title>')][0].codePointAt(0)).toBe(0x1f600);
  });

  it('replaces unrepresentable code points rather than truncating them', () => {
    expect(extractPageTitle('<title>&#xD800;</title>')).toBe('�');
    expect(extractPageTitle('<title>&#1114112;</title>')).toBe('�');
  });

  it('trims whitespace that only appears after decoding', () => {
    expect(extractPageTitle('<title>&#32;Hello&#32;</title>')).toBe('Hello');
    expect(extractPageTitle('<title>&#x20;Hi&#x20;</title>')).toBe('Hi');
  });

  it('leaves references it does not support untouched', () => {
    // Out of scope per issue #94: non-XML named entities and semicolonless refs.
    expect(extractPageTitle('<title>a &nbsp; b</title>')).toBe('a &nbsp; b');
    expect(extractPageTitle('<title>a &#39 b</title>')).toBe('a &#39 b');
  });
});
