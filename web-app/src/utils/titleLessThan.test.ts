import { describe, expect, it } from 'vitest';
import { extractPageTitle } from './url';

describe('extractPageTitle with "<" in the title', () => {
  it('keeps the whole title', () => {
    expect(extractPageTitle('<title>if a < b then c</title>')).toBe('if a < b then c');
    expect(extractPageTitle('<title>The <b> element</title><p>x</p>')).toBe('The <b> element');
  });

  it('stops at the first end tag', () => {
    expect(extractPageTitle('<title>One</title><svg><title>Two</title></svg>')).toBe('One');
  });
});
