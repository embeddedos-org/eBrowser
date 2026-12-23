import { describe, expect, it } from 'vitest';
import { normalizeInput } from './url';

const search = (q: string) => `https://search.test/?q=${encodeURIComponent(q)}`;

describe('text with a colon in the address bar', () => {
  it('searches for a search operator or a word followed by a colon', () => {
    for (const text of ['site:github.com', 'site:github.com ebrowser', 'define:browser', 'todo: buy milk']) {
      expect(normalizeInput(text, search)).toBe(search(text));
    }
  });

  it('still opens addresses', () => {
    expect(normalizeInput('https://example.com/a', search)).toBe('https://example.com/a');
    expect(normalizeInput('ftp://example.com/a', search)).toBe('ftp://example.com/a');
    expect(normalizeInput('mailto:someone@example.com', search)).toBe('mailto:someone@example.com');
    expect(normalizeInput('view-source:https://example.com', search)).toBe('view-source:https://example.com');
  });
});
