import { describe, expect, it } from 'vitest';
import { parseURL } from './url';

describe('parseURL().domain', () => {
  it('is the registrable domain under a two-part public suffix', () => {
    expect(parseURL('https://www.bbc.co.uk/news')?.domain).toBe('bbc.co.uk');
    expect(parseURL('https://shop.example.com.au/')?.domain).toBe('example.com.au');
  });

  it('is unchanged for one-part suffixes and single labels', () => {
    expect(parseURL('https://a.b.example.com/')?.domain).toBe('example.com');
    expect(parseURL('http://localhost/')?.domain).toBe('localhost');
  });
});
