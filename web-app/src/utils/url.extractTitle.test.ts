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
});
