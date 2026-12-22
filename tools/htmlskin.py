#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
hmskin htmlskin - HTML skin <-> manifest converter ( a syntax layer the user set
aside in favour of the mini-program source; the tool stays, its contract is the
--selftest the regression gate runs )

The HTML skin is well-formed XHTML-style markup ( every tag closed, every
attribute quoted ) parsed with the stdlib ElementTree - no dependencies. It is
a constrained profile over the JSON manifest: same model, web-friendly
syntax. Conversion is build-time; the engine keeps loading the JSON.

Usage ( paths relative to the repo root ):
python tools\\htmlskin.py to-html     [manifest] [html]   JSON manifest -> HTML ( default: demo skin )
python tools\\htmlskin.py to-manifest [html] [manifest]   HTML -> JSON manifest ( indent 2, no trailing newline )
python tools\\htmlskin.py --check     [html]              lint: profile tags / attributes / CSS properties
python tools\\htmlskin.py --selftest                      round-trip on the demo skin + hand-written snippets
"""

import os
import re
import sys
import json
import argparse
from collections import OrderedDict
from xml.etree import ElementTree as ET
from xml.sax.saxutils import escape, quoteattr

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DEMO_MANIFEST = os.path.join(REPO, 'demo', 'assets', 'demo.hm.manifest')
DEMO_HTML = os.path.join(REPO, 'demo', 'assets', 'demo.hm.html')

INT_RE = re.compile(r'^-?\d+$')
FLOAT_RE = re.compile(r'^-?\d+\.\d+$')
HEX_RE = re.compile(r'^#([0-9A-Fa-f]{6})$')


class SkinError(Exception):
    pass


# ----------------------------------------------------------------------------
# scalar typing: attribute / text value <-> python value
#   int / float / true|false are inferred; '...' ( single-quoted ) forces a string
# ----------------------------------------------------------------------------

def typed(text):
    if text is None:
        return ''
    if len(text) >= 3 and text.startswith("='") and text.endswith("'"):
        return text[2:-1]
    s = text.strip()
    if s == 'true':
        return True
    if s == 'false':
        return False
    if INT_RE.match(s):
        return int(s)
    if FLOAT_RE.match(s):
        return float(s)
    return s


def untyped(v):
    if v is True:
        return 'true'
    if v is False:
        return 'false'
    if isinstance(v, int):
        return str(v)
    if isinstance(v, float):
        return repr(v)
    s = str(v)
    if (s != s.strip() or s in ('true', 'false') or INT_RE.match(s) or FLOAT_RE.match(s)
            or s.startswith("='") or '\n' in s or '\t' in s or '\r' in s):
        return "='" + s + "'"
    return s


# ----------------------------------------------------------------------------
# generic order-faithful form ( the fallback for anything the profile does not
# know ): every key is a child element, scalars are text, a list is an element
# whose children are all <item>. Key order == document order.
# ----------------------------------------------------------------------------

def emit_value(name, value, ind, out):
    pad = ' ' * ind
    if isinstance(value, list):
        if not value:
            out.append('%s<%s/>' % (pad, name))
            return
        out.append('%s<%s>' % (pad, name))
        for v in value:
            emit_value('item', v, ind + 2, out)
        out.append('%s</%s>' % (pad, name))
    elif isinstance(value, dict):
        if not value:
            out.append('%s<%s data-object="1"/>' % (pad, name))
            return
        out.append('%s<%s>' % (pad, name))
        for k, v in value.items():
            emit_value(k, v, ind + 2, out)
        out.append('%s</%s>' % (pad, name))
    else:
        out.append('%s<%s>%s</%s>' % (pad, name, escape(untyped(value)), name))


def parse_generic(elem):
    kids = list(elem)
    if kids and not elem.attrib and all(k.tag == 'item' for k in kids):
        return [parse_generic(k) for k in kids]
    if kids or elem.attrib:
        # attributes first ( document order ), then child elements
        obj = OrderedDict()
        for k, v in elem.attrib.items():
            if k == 'data-object':
                continue
            obj[k] = typed(v)
        for k in kids:
            if k.tag in obj:
                raise SkinError('<%s>: duplicate key <%s>' % (elem.tag, k.tag))
            obj[k.tag] = parse_generic(k)
        return obj
    return typed(elem.text)


# ----------------------------------------------------------------------------
# element writing helpers
# ----------------------------------------------------------------------------

def _attrs(pairs):
    return ''.join(' %s=%s' % (k, quoteattr(untyped(v))) for k, v in pairs)


def leaf(tag, pairs, ind):
    return '%s<%s%s/>' % (' ' * ind, tag, _attrs(pairs))


def open_tag(tag, pairs, ind):
    return '%s<%s%s>' % (' ' * ind, tag, _attrs(pairs))


def close_tag(tag, ind):
    return '%s</%s>' % (' ' * ind, tag)


# ----------------------------------------------------------------------------
# resource / misc sections ( flat records )
# ----------------------------------------------------------------------------

def keys_are(obj, keys):
    return isinstance(obj, dict) and list(obj.keys()) == list(keys)


def emit_record_list(section, items, mapping, ind, out, **section_attrs):
    out.append(open_tag(section, list(section_attrs.items()), ind))
    for o in items:
        out.append(leaf(_RECORD_TAG[section], [(mapping.get(k, k), v) for k, v in o.items()], ind + 2))
    out.append(close_tag(section, ind))


def parse_record_list(elem, mapping):
    """mapping: manifest key -> attribute name ( same direction as the emitters )."""
    rev = {v: k for k, v in mapping.items()}
    items = []
    for c in elem:
        obj = OrderedDict()
        for name, val in c.attrib.items():
            obj[rev.get(name, name)] = typed(val)
        items.append(obj)
    return items


_RECORD_TAG = {'fonts': 'font', 'pics': 'pic', 'msgsinks': 'sink'}


def emit_pics(rawpic, ind, out):
    if (keys_are(rawpic, ['DirPath', 'PicFiles'])
            and all(keys_are(p, ['id', 'name']) for p in rawpic['PicFiles'])):
        out.append(open_tag('pics', [('dir', rawpic['DirPath'])], ind))
        for p in rawpic['PicFiles']:
            out.append(leaf('pic', [('id', p['id']), ('name', p['name'])], ind + 2))
        out.append(close_tag('pics', ind))
    else:
        emit_value('RawPic', rawpic, ind, out)


def parse_pics(elem):
    files = [OrderedDict([('id', typed(c.get('id'))), ('name', typed(c.get('name')))]) for c in elem]
    d = OrderedDict()
    if elem.get('dir') is not None:
        d['DirPath'] = typed(elem.get('dir'))
    d['PicFiles'] = files
    return d


def emit_fonts(fonts, ind, out):
    m = OrderedDict([('id', 'id'), ('FaceName', 'face'), ('Style', 'style'), ('SizeUnit', 'unit'), ('Size', 'size')])
    if all(keys_are(f, m.keys()) for f in fonts):
        emit_record_list('fonts', fonts, m, ind, out)
    else:
        emit_value('Font', fonts, ind, out)


def parse_fonts(elem):
    return parse_record_list(elem, OrderedDict([('id', 'id'), ('FaceName', 'face'), ('Style', 'style'),
                                                 ('SizeUnit', 'unit'), ('Size', 'size')]))


def emit_colors(colors, ind, out):
    if all(keys_are(c, ['id', 'R', 'G', 'B']) for c in colors):
        out.append(open_tag('colors', [], ind))
        for c in colors:
            out.append(leaf('color', [('id', c['id']), ('value', '#%02X%02X%02X' % (c['R'], c['G'], c['B']))], ind + 2))
        out.append(close_tag('colors', ind))
    else:
        emit_value('Color', colors, ind, out)


def parse_colors(elem):
    items = []
    for c in elem:
        m = HEX_RE.match(c.get('value', ''))
        if not m:
            raise SkinError('<color> value must be #RRGGBB, got %r' % c.get('value'))
        r, g, b = (int(m.group(1)[i:i + 2], 16) for i in (0, 2, 4))
        items.append(OrderedDict([('id', typed(c.get('id'))), ('R', r), ('G', g), ('B', b)]))
    return items


def _emit_marked(section, tag, items, extra, flag_key, ind, out):
    """CoordinateSystem / MsgSink: { …, <flag_key>, PropId|CtrlId, … } -> mark="Flag:id"."""
    out.append(open_tag(section, [], ind))
    for o in items:
        pairs = []
        for k, v in o.items():
            if k in extra:
                pairs.append((extra[k], v))
            elif k == flag_key:
                continue
            elif k in ('PropId', 'CtrlId'):
                pairs.append(('mark', '%s:%d' % (o.get(flag_key, k), v)))
            else:
                pairs.append((k, v))
        out.append(leaf(tag, pairs, ind + 2))
    out.append(close_tag(section, ind))


def _parse_marked(elem, mapping, flag_key):
    rev = {v: k for k, v in mapping.items()}
    items = []
    for c in elem:
        obj = OrderedDict()
        for name, val in c.attrib.items():
            if name == 'mark':
                flag, _, ident = val.partition(':')
                if flag not in ('PropId', 'CtrlId') or not INT_RE.match(ident):
                    raise SkinError('<%s mark>: expected PropId:N|CtrlId:N, got %r' % (c.tag, val))
                obj[flag_key] = flag
                obj[flag] = int(ident)
            else:
                obj[rev.get(name, name)] = typed(val)
        items.append(obj)
    return items


def emit_events(events, ind, out):
    out.append(open_tag('events', [], ind))
    for e in events:
        for name, v in e.items():
            out.append('%s<event name=%s>%s</event>' % (' ' * (ind + 2), quoteattr(name), escape(untyped(v))))
    out.append(close_tag('events', ind))


def parse_events(elem):
    return [OrderedDict([(c.get('name'), typed(c.text))]) for c in elem]


def emit_enums(enums, ind, out):
    out.append(open_tag('enums', [], ind))
    for e in enums:
        out.append(open_tag('enum', [('name', e['Name'])], ind + 2))
        for n, v in e['Ids'].items():
            out.append('%s<id name=%s>%s</id>' % (' ' * (ind + 4), quoteattr(n), escape(untyped(v))))
        out.append(close_tag('enum', ind + 2))
    out.append(close_tag('enums', ind))


def parse_enums(elem):
    items = []
    for e in elem:
        ids = OrderedDict()
        for i in e:
            ids[i.get('name')] = typed(i.text)
        items.append(OrderedDict([('Name', typed(e.get('name'))), ('Ids', ids)]))
    return items


def emit_single(section, tag, obj, mapping, ind, out):
    if keys_are(obj, mapping.keys()):
        out.append(leaf(tag, [(mapping[k], v) for k, v in obj.items()], ind))
    else:
        emit_value(section, obj, ind, out)


def parse_single(elem, mapping):
    """mapping: manifest key -> attribute name."""
    rev = {v: k for k, v in mapping.items()}
    obj = OrderedDict()
    for name, val in elem.attrib.items():
        obj[rev.get(name, name)] = typed(val)
    return obj


# ----------------------------------------------------------------------------
# WMP: <wmp id class> + body children in original key order. DistrictObjs is
# the one profile child (<district>); everything else ( DrawTool, BufStrategy,
# class Cfg objects, TabBtns ) uses the generic form, so any WMP class works.
# ----------------------------------------------------------------------------

_POS_DOCK_KEYS = ['PDCName', 'eDockType', 'm_space1', 'm_space2', 'm_space3', 'm_nThickness']
_POS_OFFSET_KEYS = ['PDCName', 'm_nOffsetL', 'm_nOffsetT', 'm_nOffsetR', 'm_nOffsetB']
_FIX_KEYS = ['m_ufixL', 'm_ufixR', 'm_ufixT', 'm_ufixB']
_SELECT_KEYS = ['L', 'R', 'T', 'B']   # the order the skins use ( see _show_pairs )


def emit_pos(pd, ind, out):
    if keys_are(pd, _POS_DOCK_KEYS):
        pairs = [('type', 'dock'), ('dock', pd['eDockType']),
                 ('space', '%d,%d,%d' % (pd['m_space1'], pd['m_space2'], pd['m_space3'])),
                 ('thick', pd['m_nThickness'])]
        out.append(leaf('pos', pairs, ind))
    elif keys_are(pd, _POS_OFFSET_KEYS):
        pairs = [('type', 'offset'), ('inset', '%d,%d,%d,%d' % (pd['m_nOffsetL'], pd['m_nOffsetT'],
                                                               pd['m_nOffsetR'], pd['m_nOffsetB']))]
        out.append(leaf('pos', pairs, ind))
    else:
        emit_value('PosDecoder', pd, ind, out)


def parse_pos(elem):
    t = elem.get('type')
    obj = OrderedDict()
    if t == 'dock':
        obj['PDCName'] = 'hm_posdecoder_dock'
        obj['eDockType'] = _need(elem, 'dock')
        s = _ints(_need(elem, 'space'), 3, 'space')
        obj['m_space1'], obj['m_space2'], obj['m_space3'] = s
        obj['m_nThickness'] = _ints(_need(elem, 'thick'), 1, 'thick')[0]
    elif t == 'offset':
        obj['PDCName'] = 'hm_posdecoder_offset'
        v = _ints(_need(elem, 'inset'), 4, 'inset')
        obj['m_nOffsetL'], obj['m_nOffsetT'], obj['m_nOffsetR'], obj['m_nOffsetB'] = v
    else:
        raise SkinError('<pos> needs type="dock|offset", got %r' % t)
    _reject_extra(elem, {'type', 'dock', 'space', 'thick', 'inset'})
    return obj


def _need(elem, name):
    v = elem.get(name)
    if v is None:
        raise SkinError('<%s> is missing the %s attribute' % (elem.tag, name))
    return v


def _reject_extra(elem, allowed):
    for a in elem.attrib:
        if a not in allowed:
            raise SkinError('<%s>: unknown attribute %r ( allowed: %s )' % (elem.tag, a, ', '.join(sorted(allowed))))


def _ints(text, n, what):
    parts = [p.strip() for p in text.split(',')]
    if len(parts) != n:
        raise SkinError('%s: expected %d comma-separated integers, got %r' % (what, n, text))
    out = []
    for p in parts:
        if not INT_RE.match(p):
            raise SkinError('%s: %r is not an integer' % (what, p))
        out.append(int(p))
    return out


def _show_pairs(u):
    """UIRes -> <show> attribute pairs in original key order, or None ( generic )."""
    kind = u.get('UIResName', '').rsplit('_', 1)[-1]
    if kind not in ('pic', 'text', 'color') or list(u.keys())[0] != 'UIResName':
        return None
    pairs = [('res', kind)]
    keys = list(u.keys())
    i = 1
    while i < len(keys):
        k = keys[i]
        if k in ('RawPicId', 'RawColorId'):
            pairs.append(('raw', u[k]))
        elif k == 'm_rcSelect' and isinstance(u[k], dict) and sorted(u[k]) == ['B', 'L', 'R', 'T']:
            pairs.append(('select', '%d,%d,%d,%d' % tuple(u[k][s] for s in _SELECT_KEYS)))
            if list(u[k].keys()) != _SELECT_KEYS:
                return None   # a different inner order: stay generic ( order-faithful )
        elif k == 'm_ufixL' and keys[i:i + 4] == _FIX_KEYS:
            pairs.append(('fix', '%d,%d,%d,%d' % tuple(u[s] for s in _FIX_KEYS)))
            i += 3
        elif k == 'Font':
            pairs.append(('font', u[k]))
        elif k == 'Color':
            pairs.append(('color', u[k]))
        elif k == 'text':
            pairs.append(('text', u[k]))
        elif k == 'Alignment':
            pairs.append(('align', u[k]))
        else:
            return None
        i += 1
    return pairs


def parse_show(elem):
    _reject_extra(elem, {'res', 'raw', 'fix', 'select', 'font', 'color', 'text', 'align'})
    kind = _need(elem, 'res')
    if kind not in ('pic', 'text', 'color'):
        raise SkinError('<show res>: expected pic|text|color, got %r' % kind)
    u = OrderedDict([('UIResName', 'hm_rs_uires_' + kind)])
    for name, val in elem.attrib.items():
        if name == 'res':
            continue
        if name == 'raw':
            if kind == 'text':
                raise SkinError('<show res="text"> has no raw')
            u['RawPicId' if kind == 'pic' else 'RawColorId'] = typed(val)
        elif name == 'fix':
            for k, v in zip(_FIX_KEYS, _ints(val, 4, 'fix')):
                u[k] = v
        elif name == 'select':
            u['m_rcSelect'] = OrderedDict(zip(_SELECT_KEYS, _ints(val, 4, 'select')))
        elif name == 'font':
            u['Font'] = typed(val)
        elif name == 'color':
            u['Color'] = typed(val)
        elif name == 'text':
            u['text'] = typed(val)
        elif name == 'align':
            u['Alignment'] = typed(val)
    show = OrderedDict([('UIRes', u)])
    for child in elem:
        if child.tag == 'pos':
            if 'PosDecoder' in show:
                raise SkinError('<show>: more than one <pos>')
            show['PosDecoder'] = parse_pos(child)
        elif child.tag == 'PosDecoder':
            show['PosDecoder'] = parse_generic(child)
        else:
            raise SkinError('<show>: unknown child <%s>' % child.tag)
    return show


def emit_show(show, ind, out):
    pairs = _show_pairs(show.get('UIRes', {}))
    if pairs is None or not keys_are(show, ['UIRes'] + (['PosDecoder'] if 'PosDecoder' in show else [])):
        emit_value('show', show, ind, out)   # generic: <show><UIRes>…</UIRes>…</show>
        return
    pos = show.get('PosDecoder')
    if pos is None:
        out.append(leaf('show', pairs, ind))
    elif keys_are(pos, _POS_DOCK_KEYS) or keys_are(pos, _POS_OFFSET_KEYS):
        out.append(open_tag('show', pairs, ind))
        emit_pos(pos, ind + 2, out)
        out.append(close_tag('show', ind))
    else:
        # rare decoder shape: keep the generic PosDecoder child
        out.append(open_tag('show', pairs, ind))
        emit_value('PosDecoder', pos, ind + 2, out)
        out.append(close_tag('show', ind))


def emit_districts(districts, ind, out):
    for d in districts:
        if not keys_are(d, ['id', 'ShowObjs']) or not d['ShowObjs']:
            emit_value('DistrictObjs', [d], ind, out)
            continue
        out.append(open_tag('district', [('id', d['id'])], ind))
        for s in d['ShowObjs']:
            emit_show(s, ind + 2, out)
        out.append(close_tag('district', ind))


def parse_district(elem):
    _reject_extra(elem, {'id'})
    shows = []
    for child in elem:
        if child.tag == 'show' and child.get('res') is not None:
            shows.append(parse_show(child))
        elif child.tag == 'show':
            shows.append(parse_generic(child))   # generic fallback form
        else:
            raise SkinError('<district>: unknown child <%s>' % child.tag)
    return OrderedDict([('id', typed(_need(elem, 'id'))), ('ShowObjs', shows)])


def emit_wmps(wmps, ind, out):
    out.append(open_tag('wmps', [], ind))
    for w in wmps:
        if list(w.keys())[:2] != ['idWMP', 'WMPClsName']:
            emit_value('item', w, ind + 2, out)
            continue
        out.append(open_tag('wmp', [('id', w['idWMP']), ('class', w['WMPClsName'])], ind + 2))
        for k, v in w.items():
            if k in ('idWMP', 'WMPClsName'):
                continue
            if k == 'DistrictObjs':
                emit_districts(v, ind + 4, out)
            else:
                emit_value(k, v, ind + 4, out)
        out.append(close_tag('wmp', ind + 2))
    out.append(close_tag('wmps', ind))


def parse_wmps(elem):
    wmps = []
    for w in elem:
        if w.tag == 'item':
            wmps.append(parse_generic(w))
            continue
        if w.tag != 'wmp':
            raise SkinError('<wmps>: unknown child <%s>' % w.tag)
        _reject_extra(w, {'id', 'class'})
        obj = OrderedDict([('idWMP', typed(_need(w, 'id'))), ('WMPClsName', _need(w, 'class'))])
        districts = None
        for child in w:
            if child.tag == 'district':
                if districts is None:
                    districts = []
                    obj['DistrictObjs'] = districts
                districts.append(parse_district(child))
            elif child.tag == 'DistrictObjs':
                obj['DistrictObjs'] = parse_generic(child)
            elif child.tag in obj:
                raise SkinError('<wmp id=%s>: duplicate key <%s>' % (obj['idWMP'], child.tag))
            else:
                obj[child.tag] = parse_generic(child)
        wmps.append(obj)
    return wmps


# ----------------------------------------------------------------------------
# keelobj tree: <k id clip? msgsource parent? coord layout|style ref? wmp>
#   - nested <k> implies ParentKeelObjId ( canonical position: after the
#     message source ); a flat <k parent="N"> carries it at its attribute position
#   - style -> layout decoder ( bijective )
# ----------------------------------------------------------------------------

_CORNER_KEYS = ['DecoderType', 'RefKeelObjId', 'm_eCornerType', 'm_width', 'm_height', 'm_space1', 'm_space2']
_DOCK_KEYS = ['DecoderType', 'RefKeelObjId', 'm_eDockType', 'm_space1', 'm_space2', 'm_space3', 'm_thickness']
_OFFSET_KEYS = ['DecoderType', 'RefKeelObjId', 'm_nOffsetL', 'm_nOffsetT', 'm_nOffsetR', 'm_nOffsetB']

_CORNER_ANCHORS = {'CORNER_LT': ('left', 'top'), 'CORNER_LB': ('left', 'bottom'),
                   'CORNER_RT': ('right', 'top'), 'CORNER_RB': ('right', 'bottom')}
STYLE_PROPS = ('left', 'top', 'right', 'bottom', 'width', 'height')
_DECODER_KEYS = {'DecoderType', 'RefKeelObjId', 'm_eCornerType', 'm_width', 'm_height', 'm_space1', 'm_space2',
                 'm_space3', 'm_eDockType', 'm_thickness', 'm_nOffsetL', 'm_nOffsetT', 'm_nOffsetR', 'm_nOffsetB'}


def _style(items):
    return '; '.join('%s:%dpx' % (k, v) for k, v in items)


def _layout_pairs(lo):
    """LayoutObj -> attribute pairs ( coord + decoder ) in original key order, or None."""
    if not keys_are(lo, ['CSId', 'LayoutDecoder']):
        return None
    ld = lo['LayoutDecoder']
    t = ld.get('DecoderType')
    pairs = [('coord', lo['CSId'])]
    if t == 'hm_layoutdecoder_corner' and keys_are(ld, _CORNER_KEYS) and ld['m_eCornerType'] in _CORNER_ANCHORS:
        h, v = _CORNER_ANCHORS[ld['m_eCornerType']]
        pairs.append(('style', _style([(h, ld['m_space1']), (v, ld['m_space2']),
                                       ('width', ld['m_width']), ('height', ld['m_height'])])))
        pairs.append(('ref', ld['RefKeelObjId']))
    elif t == 'hm_layoutdecoder_dock' and keys_are(ld, _DOCK_KEYS):
        d = ld['m_eDockType']
        s1, s2, s3, th = ld['m_space1'], ld['m_space2'], ld['m_space3'], ld['m_thickness']
        if d == 'DOCK_TOP':
            st = [('top', s1), ('left', s2), ('right', s3), ('height', th)]
        elif d == 'DOCK_BOTTOM':
            st = [('bottom', s1), ('left', s2), ('right', s3), ('height', th)]
        elif d == 'DOCK_LEFT':
            st = [('left', s1), ('top', s2), ('bottom', s3), ('width', th)]
        elif d == 'DOCK_RIGHT':
            st = [('right', s1), ('top', s2), ('bottom', s3), ('width', th)]
        else:
            return None
        pairs.append(('style', _style(st)))
        pairs.append(('ref', ld['RefKeelObjId']))
    elif t == 'hm_layoutdecoder_offset' and keys_are(ld, _OFFSET_KEYS):
        pairs.append(('style', _style([('left', ld['m_nOffsetL']), ('top', ld['m_nOffsetT']),
                                       ('right', ld['m_nOffsetR']), ('bottom', ld['m_nOffsetB'])])))
        pairs.append(('ref', ld['RefKeelObjId']))
    elif t in ('hm_layoutdecoder_clientarea', 'hm_layoutdecoder_wndarea'):
        if list(ld.keys()) == ['DecoderType', 'RefKeelObjId']:
            pairs.append(('layout', t.rsplit('_', 1)[-1]))
            pairs.append(('ref', ld['RefKeelObjId']))
        elif list(ld.keys()) == ['DecoderType']:
            pairs.append(('layout', t.rsplit('_', 1)[-1]))
        else:
            return None
    elif set(ld) <= _DECODER_KEYS and 'DecoderType' in ld:
        # a decoder in a non-canonical key order: spell its fields out as plain
        # attributes in that order ( the converter maps them back 1:1 )
        return pairs + [(k, v) for k, v in ld.items()]
    else:
        return None
    return pairs


def _parse_style(text):
    props = OrderedDict()
    for part in text.split(';'):
        part = part.strip()
        if not part:
            continue
        name, sep, val = part.partition(':')
        name = name.strip()
        val = val.strip()
        if not sep or name not in STYLE_PROPS:
            raise SkinError('style: unknown property %r ( allowed: %s )' % (name, ', '.join(STYLE_PROPS)))
        if name in props:
            raise SkinError('style: duplicate property %r' % name)
        if val.endswith('px'):
            val = val[:-2].strip()
        if not INT_RE.match(val):
            raise SkinError('style %s: expected an integer px value, got %r' % (name, val))
        props[name] = int(val)
    return props


def _decoder_from_attrs(coord, style, layout, ref):
    """attribute form -> LayoutObj. type inference: width+height -> corner,
    height -> dock top/bottom, width -> dock left/right, else offset."""
    ld = OrderedDict()
    if style is not None and layout is None:
        p = _parse_style(style)
        if 'width' in p and 'height' in p:
            h = [k for k in ('left', 'right') if k in p]
            v = [k for k in ('top', 'bottom') if k in p]
            if len(h) != 1 or len(v) != 1:
                raise SkinError('style: a corner needs exactly one of left|right and one of top|bottom')
            corner = 'CORNER_' + {'left': 'L', 'right': 'R'}[h[0]] + {'top': 'T', 'bottom': 'B'}[v[0]]
            ld['DecoderType'] = 'hm_layoutdecoder_corner'
            if ref is not None:
                ld['RefKeelObjId'] = typed(ref)
            ld['m_eCornerType'] = corner
            ld['m_width'] = p['width']
            ld['m_height'] = p['height']
            ld['m_space1'] = p[h[0]]
            ld['m_space2'] = p[v[0]]
        elif 'height' in p:
            edge = [k for k in ('top', 'bottom') if k in p]
            if len(edge) != 1:
                raise SkinError('style: a dock needs exactly one of top|bottom ( plus height )')
            ld['DecoderType'] = 'hm_layoutdecoder_dock'
            if ref is not None:
                ld['RefKeelObjId'] = typed(ref)
            ld['m_eDockType'] = 'DOCK_' + edge[0].upper()
            ld['m_space1'] = p[edge[0]]
            ld['m_space2'] = p.get('left', 0)
            ld['m_space3'] = p.get('right', 0)
            ld['m_thickness'] = p['height']
        elif 'width' in p:
            edge = [k for k in ('left', 'right') if k in p]
            if len(edge) != 1:
                raise SkinError('style: a dock needs exactly one of left|right ( plus width )')
            ld['DecoderType'] = 'hm_layoutdecoder_dock'
            if ref is not None:
                ld['RefKeelObjId'] = typed(ref)
            ld['m_eDockType'] = 'DOCK_' + edge[0].upper()
            ld['m_space1'] = p[edge[0]]
            ld['m_space2'] = p.get('top', 0)
            ld['m_space3'] = p.get('bottom', 0)
            ld['m_thickness'] = p['width']
        else:
            ld['DecoderType'] = 'hm_layoutdecoder_offset'
            if ref is not None:
                ld['RefKeelObjId'] = typed(ref)
            ld['m_nOffsetL'] = p.get('left', 0)
            ld['m_nOffsetT'] = p.get('top', 0)
            ld['m_nOffsetR'] = p.get('right', 0)
            ld['m_nOffsetB'] = p.get('bottom', 0)
    elif layout is not None and style is None:
        if layout not in ('clientarea', 'wndarea'):
            raise SkinError('layout: expected clientarea|wndarea, got %r' % layout)
        ld['DecoderType'] = 'hm_layoutdecoder_' + layout
        if ref is not None:
            ld['RefKeelObjId'] = typed(ref)
    else:
        raise SkinError('<k>: needs exactly one of style="..." or layout="clientarea|wndarea"')
    return OrderedDict([('CSId', typed(coord)), ('LayoutDecoder', ld)])


def _msgsource_pairs(src):
    if keys_are(src, ['Type', 'MsgSinkId']):
        return ('msgsource', 'sink:%d' % src['MsgSinkId'])
    if keys_are(src, ['Type', 'KeelObjId']):
        return ('msgsource', 'keelobj:%d' % src['KeelObjId'])
    return None


def _wmp_str(refs):
    return ','.join('%d:[%s]' % (r['id'], ','.join(str(e) for e in r['RegEvts'])) for r in refs)


_WMP_REF_RE = re.compile(r'(\d+):\[([\d,\s]*)\]')
_WMP_LIST_RE = re.compile(r'^\s*\d+:\[[\d,\s]*\](\s*,\s*\d+:\[[\d,\s]*\])*\s*$')


def _k_pairs(node, nested):
    """keelobj -> attribute pairs in original key order, or None ( generic )."""
    pairs = []
    for k, v in node.items():
        if k == 'idKeelObj':
            pairs.append(('id', v))
        elif k == 'ClipChildren':
            pairs.append(('clip', v))
        elif k == 'WndMsgSource':
            p = _msgsource_pairs(v)
            if p is None:
                return None
            pairs.append(p)
        elif k == 'ParentKeelObjId':
            if not nested:
                pairs.append(('parent', v))
        elif k == 'LayoutObj':
            p = _layout_pairs(v)
            if p is None:
                return None
            pairs.extend(p)
        elif k == 'WMP':
            if not isinstance(v, list) or not all(keys_are(r, ['id', 'RegEvts']) for r in v):
                return None
            pairs.append(('wmp', _wmp_str(v)))
        else:
            return None
    return pairs


def _parent_canonical(node):
    """ParentKeelObjId sits right after the message source ( or ClipChildren )."""
    keys = list(node.keys())
    if 'ParentKeelObjId' not in keys:
        return True
    i = keys.index('ParentKeelObjId')
    j = keys.index('WndMsgSource')
    return i == j + 1


def emit_keelobjs(nodes, ind, out):
    """Greedy nesting, order-faithful by construction: a node opens an element
    only when all its children sit right behind it in the array ( each child
    may open its own children the same way ); every other node is a flat <k>
    with an explicit parent attribute at its original key position."""
    out.append(open_tag('keelobjs', [], ind))
    children = OrderedDict()
    for n in nodes:
        p = n.get('ParentKeelObjId')
        if p is not None:
            children.setdefault(p, []).append(n)
    nestable_cache = {}

    def nestable(n):
        v = nestable_cache.get(n['idKeelObj'])
        if v is None:
            v = _parent_canonical(n) and _k_pairs(n, True) is not None
            nestable_cache[n['idKeelObj']] = v
        return v

    def emit(i, nested):
        n = nodes[i]
        pairs = _k_pairs(n, nested)
        if pairs is None:
            emit_value('item', n, ind + 2, out)
            return i + 1
        kids = children.get(n['idKeelObj'], [])
        j = i + 1
        ki = 0
        # open only when the first child sits right behind us; then absorb
        # consecutive children ( each with its own subtree ) until the array
        # moves on - the remaining children stay flat at their original spots.
        if kids and j < len(nodes) and nodes[j]['idKeelObj'] == kids[0]['idKeelObj'] and nestable(kids[0]):
            out.append(open_tag('k', pairs, ind + 2))
            while (ki < len(kids) and j < len(nodes) and nodes[j]['idKeelObj'] == kids[ki]['idKeelObj']
                   and nestable(kids[ki])):
                j = emit(j, True)
                ki += 1
            out.append(close_tag('k', ind + 2))
            return j
        out.append(leaf('k', pairs, ind + 2))
        return i + 1

    i = 0
    while i < len(nodes):
        i = emit(i, False)
    out.append(close_tag('keelobjs', ind))


_K_ATTRS = {'id', 'clip', 'msgsource', 'parent', 'coord', 'style', 'layout', 'ref', 'wmp'}


def _parse_k(elem, parent_id):
    _reject_extra(elem, _K_ATTRS | _DECODER_KEYS)
    # decoder fields spelled out = the run of plain-name attributes right after coord
    dec_fields = []
    after_coord = False
    for name, val in elem.attrib.items():
        if name == 'coord':
            after_coord = True
        elif name in _DECODER_KEYS:
            if not after_coord:
                raise SkinError('<k>: decoder field %r must follow coord' % name)
            dec_fields.append((name, val))
        elif after_coord:
            break   # a profile attribute ends the decoder run
    if dec_fields and (elem.get('style') is not None or elem.get('layout') is not None):
        raise SkinError('<k>: decoder fields and style/layout are exclusive')
    if dec_fields and not any(k == 'DecoderType' for k, _ in dec_fields):
        raise SkinError('<k>: decoder fields need DecoderType')
    obj = OrderedDict()
    for name, val in elem.attrib.items():
        if (name, val) in dec_fields:
            continue   # consumed by coord below
        if name == 'id':
            obj['idKeelObj'] = typed(val)
        elif name == 'clip':
            obj['ClipChildren'] = typed(val)
            if not isinstance(obj['ClipChildren'], bool):
                raise SkinError('<k clip>: expected true|false')
        elif name == 'msgsource':
            kind, _, ident = val.partition(':')
            if kind not in ('sink', 'keelobj') or not INT_RE.match(ident):
                raise SkinError('<k msgsource>: expected sink:N|keelobj:N, got %r' % val)
            obj['WndMsgSource'] = OrderedDict([('Type', 'MsgSink' if kind == 'sink' else 'KeelObj'),
                                                ('MsgSinkId' if kind == 'sink' else 'KeelObjId', int(ident))])
        elif name == 'parent':
            obj['ParentKeelObjId'] = typed(val)
        elif name == 'coord':
            if dec_fields:
                obj['LayoutObj'] = OrderedDict([('CSId', typed(val)),
                                                 ('LayoutDecoder', OrderedDict((k, typed(v)) for k, v in dec_fields))])
            else:
                obj['LayoutObj'] = _decoder_from_attrs(val, elem.get('style'), elem.get('layout'), elem.get('ref'))
        elif name in ('style', 'layout', 'ref'):
            if 'coord' not in elem.attrib:
                raise SkinError('<k>: style/layout/ref need coord')
        elif name == 'wmp':
            if not _WMP_LIST_RE.match(val):
                raise SkinError('<k wmp>: expected id:[events],... got %r' % val)
            refs = []
            for m in _WMP_REF_RE.finditer(val):
                evts = [int(e) for e in m.group(2).split(',') if e.strip()]
                refs.append(OrderedDict([('id', int(m.group(1))), ('RegEvts', evts)]))
            obj['WMP'] = refs
    # ParentKeelObjId: implied by nesting at the canonical position
    if parent_id is not None:
        if 'parent' in elem.attrib:
            raise SkinError('<k id=%s>: nested AND parent="..." - pick one' % elem.get('id'))
        if 'WndMsgSource' not in obj or 'idKeelObj' not in obj:
            raise SkinError('<k>: nested keelobjs need id and msgsource')
        new = OrderedDict()
        for k, v in obj.items():
            new[k] = v
            if k == 'WndMsgSource':
                new['ParentKeelObjId'] = parent_id
        obj = new
    if 'idKeelObj' not in obj:
        raise SkinError('<k>: missing id')
    return obj


def parse_keelobjs(elem):
    nodes = []

    def walk(e, parent_id):
        if e.tag == 'item':
            nodes.append(parse_generic(e))
            return
        if e.tag != 'k':
            raise SkinError('<keelobjs>: unknown child <%s>' % e.tag)
        obj = _parse_k(e, parent_id)
        nodes.append(obj)
        pid = obj['idKeelObj']
        for c in e:
            walk(c, pid)

    for c in elem:
        walk(c, None)
    return nodes


# ----------------------------------------------------------------------------
# whole document
# ----------------------------------------------------------------------------

def _section_emitters():
    return OrderedDict([
        ('HMEvent', lambda v, i, o: emit_events(v, i, o) if isinstance(v, list) and all(len(e) == 1 for e in v) else emit_value('HMEvent', v, i, o)),
        ('RawPic', lambda v, i, o: emit_pics(v, i, o)),
        ('PopupSkin', lambda v, i, o: emit_single('PopupSkin', 'popupskin', v, OrderedDict([('PropId', 'propid')]), i, o)),
        ('WndStyle', lambda v, i, o: emit_single('WndStyle', 'wndstyle', v, OrderedDict([('Corner', 'corner')]), i, o)),
        ('ENUMDISTRICTID', lambda v, i, o: emit_enums(v, i, o) if isinstance(v, list) and all(keys_are(e, ['Name', 'Ids']) for e in v) else emit_value('ENUMDISTRICTID', v, i, o)),
        ('Font', lambda v, i, o: emit_fonts(v, i, o)),
        ('Color', lambda v, i, o: emit_colors(v, i, o)),
        ('CoordinateSystem', lambda v, i, o: _emit_marked('coords', 'coord', v, OrderedDict([('CSId', 'id'), ('Type', 'type')]), 'WndMarkFlag', i, o) if isinstance(v, list) and all('WndMarkFlag' in e for e in v) else emit_value('CoordinateSystem', v, i, o)),
        ('WndMsgProcessor', lambda v, i, o: emit_wmps(v, i, o) if isinstance(v, list) else emit_value('WndMsgProcessor', v, i, o)),
        ('MsgSink', lambda v, i, o: _emit_marked('msgsinks', 'sink', v, OrderedDict([('id', 'id')]), 'WndMark', i, o) if isinstance(v, list) and all('WndMark' in e for e in v) else emit_value('MsgSink', v, i, o)),
        ('KeelObj', lambda v, i, o: emit_keelobjs(v, i, o) if isinstance(v, list) else emit_value('KeelObj', v, i, o)),
    ])


_SECTION_PARSERS = {
    'events': lambda e: parse_events(e),
    'pics': lambda e: parse_pics(e),
    'popupskin': lambda e: parse_single(e, OrderedDict([('PropId', 'propid')])),
    'wndstyle': lambda e: parse_single(e, OrderedDict([('Corner', 'corner')])),
    'enums': lambda e: parse_enums(e),
    'fonts': lambda e: parse_fonts(e),
    'colors': lambda e: parse_colors(e),
    'coords': lambda e: _parse_marked(e, OrderedDict([('CSId', 'id'), ('Type', 'type')]), 'WndMarkFlag'),
    'wmps': lambda e: parse_wmps(e),
    'msgsinks': lambda e: _parse_marked(e, OrderedDict([('id', 'id')]), 'WndMark'),
    'keelobjs': lambda e: parse_keelobjs(e),
}
_SECTION_KEY = {   # section tag -> manifest key when the tag is the profile one
    'events': 'HMEvent', 'pics': 'RawPic', 'popupskin': 'PopupSkin', 'wndstyle': 'WndStyle',
    'enums': 'ENUMDISTRICTID', 'fonts': 'Font', 'colors': 'Color', 'coords': 'CoordinateSystem',
    'wmps': 'WndMsgProcessor', 'msgsinks': 'MsgSink', 'keelobjs': 'KeelObj',
}


def to_html(manifest):
    out = ['<hmskin>']
    emitters = _section_emitters()
    for key, value in manifest.items():
        emit = emitters.get(key)
        if emit is not None:
            emit(value, 2, out)
        else:
            emit_value(key, value, 2, out)
    out.append('</hmskin>')
    out.append('')   # trailing newline ( text file convention )
    return '\n'.join(out)


def to_manifest(text):
    try:
        root = ET.fromstring(text)
    except ET.ParseError as e:
        raise SkinError('not well-formed markup: %s' % e)
    if root.tag != 'hmskin':
        raise SkinError('root element must be <hmskin>, got <%s>' % root.tag)
    if root.attrib:
        _reject_extra(root, set())
    manifest = OrderedDict()
    for sec in root:
        parser = _SECTION_PARSERS.get(sec.tag)
        key = _SECTION_KEY.get(sec.tag, sec.tag)
        if key in manifest:
            raise SkinError('duplicate section <%s>' % sec.tag)
        manifest[key] = parser(sec) if parser else parse_generic(sec)
    return manifest


def dump_manifest(manifest):
    return json.dumps(manifest, indent=2, ensure_ascii=False)


# ----------------------------------------------------------------------------
# lint
# ----------------------------------------------------------------------------

def lint(text):
    """strict parse + whitespace sanity; returns a list of problems."""
    problems = []
    try:
        to_manifest(text)
    except SkinError as e:
        problems.append(str(e))
        return problems
    if '\t' in text:
        problems.append('tabs are not allowed ( 2-space indent )')
    return problems


# ----------------------------------------------------------------------------
# selftest
# ----------------------------------------------------------------------------

def _first_diff(a, b, path='$'):
    if type(a) != type(b) and not (isinstance(a, (int, float)) and isinstance(b, (int, float))):
        return '%s: type %s != %s' % (path, type(a).__name__, type(b).__name__)
    if isinstance(a, dict):
        if list(a.keys()) != list(b.keys()):
            ka, kb = list(a.keys()), list(b.keys())
            if sorted(ka) != sorted(kb):
                return '%s: keys %s != %s' % (path, ka, kb)
            return '%s: key order %s != %s' % (path, ka, kb)
        for k in a:
            d = _first_diff(a[k], b[k], '%s.%s' % (path, k))
            if d:
                return d
        return None
    if isinstance(a, list):
        if len(a) != len(b):
            return '%s: length %d != %d' % (path, len(a), len(b))
        for i, (x, y) in enumerate(zip(a, b)):
            d = _first_diff(x, y, '%s[%d]' % (path, i))
            if d:
                return d
        return None
    if a != b:
        return '%s: %r != %r' % (path, a, b)
    return None


def _expect_error(snippet, needle, whole=False):
    doc = snippet if whole else '<hmskin>%s</hmskin>' % snippet
    try:
        to_manifest(doc)
    except SkinError as e:
        if needle not in str(e):
            raise AssertionError('error %r does not mention %r' % (str(e), needle))
        return
    raise AssertionError('no error for %r ( wanted %r )' % (doc, needle))


def selftest(manifest_path, verbose=False):
    failures = []

    def check(cond, what):
        if cond:
            if verbose:
                print('  ok   %s' % what)
        else:
            failures.append(what)
            print('  FAIL %s' % what)

    # 1) full round-trip on the real skin: byte identity
    original = open(manifest_path, encoding='utf-8').read()
    manifest = json.loads(original, object_pairs_hook=OrderedDict)
    html = to_html(manifest)
    back = to_manifest(html)
    check(dump_manifest(back) == original, 'round-trip: demo manifest byte-identical')
    d = _first_diff(manifest, back)
    check(d is None, 'round-trip: demo manifest structurally identical' + ('' if d is None else ' (%s)' % d))
    problems = lint(html)
    check(not problems, 'lint: exported HTML has no problems' + ('' if not problems else ' (%s)' % problems))
    nested_count = len(re.findall(r'<k [^>]*[^/]>', html))
    flat_count = len(re.findall(r'<k [^>]*/>', html))
    fallback = {'<item>': html.count('<item'), 'PosDecoder': html.count('<PosDecoder>'),
                'LayoutDecoder': html.count('<LayoutDecoder>'), 'show(generic)': html.count('<show>\n')}
    if verbose:
        print('  info exported HTML: %d lines, %d nested <k>, %d flat <k>, generic fallbacks %s'
              % (html.count('\n'), nested_count, flat_count, fallback))

    # 2) hand-written snippets
    def rt(snippet):
        return to_manifest('<hmskin>%s</hmskin>' % snippet)

    k = rt('<keelobjs><k id="1" msgsource="sink:10" coord="1" layout="clientarea" ref="0" wmp="1:[6],2:[]">'
           '<k id="3" msgsource="sink:10" coord="1" style="left:16px; top:48px; right:430px; bottom:40px" ref="1" wmp="19:[6]"/>'
           '</k></keelobjs>')['KeelObj']
    check(k[0]['LayoutObj'] == {'CSId': 1, 'LayoutDecoder': {'DecoderType': 'hm_layoutdecoder_clientarea', 'RefKeelObjId': 0}},
          'clientarea layout')
    check(list(k[1].keys()) == ['idKeelObj', 'WndMsgSource', 'ParentKeelObjId', 'LayoutObj', 'WMP'], 'nested <k>: parent at the canonical position')
    check(k[1]['ParentKeelObjId'] == 1, 'nested <k>: ParentKeelObjId implied')
    check(k[1]['LayoutObj']['LayoutDecoder'] == {'DecoderType': 'hm_layoutdecoder_offset', 'RefKeelObjId': 1,
                                                   'm_nOffsetL': 16, 'm_nOffsetT': 48, 'm_nOffsetR': 430, 'm_nOffsetB': 40},
          'style -> offset decoder')
    for corner, st in (('CORNER_LT', 'left:20px; top:104px; width:150px; height:42px'),
                       ('CORNER_LB', 'left:20px; bottom:10px; width:150px; height:42px'),
                       ('CORNER_RT', 'right:20px; top:10px; width:150px; height:42px'),
                       ('CORNER_RB', 'right:20px; bottom:10px; width:150px; height:42px')):
        ld = rt('<keelobjs><k id="9" msgsource="sink:10" coord="1" style="%s" ref="12" wmp="4:[]"/></keelobjs>' % st)['KeelObj'][0]['LayoutObj']['LayoutDecoder']
        check(ld['m_eCornerType'] == corner and ld['m_space1'] == 20 and ld['m_space2'] == (104 if 'top:104' in st else 10)
              and ld['m_width'] == 150 and ld['m_height'] == 42 and list(ld.keys()) == _CORNER_KEYS,
              'style -> corner %s' % corner)
    for dock, st in (('DOCK_TOP', 'top:104px; left:20px; right:40px; height:34px'),
                     ('DOCK_BOTTOM', 'bottom:20px; left:20px; right:40px; height:34px'),
                     ('DOCK_LEFT', 'left:16px; top:48px; bottom:40px; width:210px'),
                     ('DOCK_RIGHT', 'right:20px; top:48px; bottom:40px; width:12px')):
        ld = rt('<keelobjs><k id="9" msgsource="sink:10" coord="1" style="%s" ref="12" wmp="4:[]"/></keelobjs>' % st)['KeelObj'][0]['LayoutObj']['LayoutDecoder']
        check(ld['m_eDockType'] == dock and ld['m_space1'] == (104 if dock == 'DOCK_TOP' else 16 if dock == 'DOCK_LEFT' else 20)
              and ld['m_thickness'] == (210 if dock == 'DOCK_LEFT' else 12 if dock == 'DOCK_RIGHT' else 34)
              and list(ld.keys()) == _DOCK_KEYS, 'style -> dock %s' % dock)
    flat = rt('<keelobjs><k id="1" msgsource="sink:10" coord="1" layout="wndarea" wmp="1:[6]"/>'
              '<k id="2" msgsource="keelobj:1" clip="true" coord="1" style="left:0; right:15; top:0; bottom:0" wmp="19:[6],88:[6,11]" parent="1"/></keelobjs>')['KeelObj']
    check(flat[1] == {'idKeelObj': 2, 'WndMsgSource': {'Type': 'KeelObj', 'KeelObjId': 1}, 'ClipChildren': True, 'LayoutObj': {'CSId': 1, 'LayoutDecoder': {'DecoderType': 'hm_layoutdecoder_offset', 'm_nOffsetL': 0, 'm_nOffsetT': 0, 'm_nOffsetR': 15, 'm_nOffsetB': 0}}, 'WMP': [{'id': 19, 'RegEvts': [6]}, {'id': 88, 'RegEvts': [6, 11]}], 'ParentKeelObjId': 1},
          'flat <k parent>: key order follows the attribute order ( no ref -> no RefKeelObjId )')
    w = rt('<wmps><wmp id="4" class="hm_wmp_button"><DrawTool>Gdiplus</DrawTool><TabBtns><item><Title>Basics</Title></item><item><Title>=\'258\'</Title></item></TabBtns>'
           '<district id="0"><show res="pic" raw="35" fix="6,6,6,6" select="1,2,3,4"><pos type="dock" dock="DOCK_LEFT" space="5,5,5" thick="15"/></show>'
           '<show res="text" text="查看皮肤清单" font="0" color="1" align="1"><pos type="offset" inset="5,5,5,5"/></show>'
           '<show res="color" raw="3"/></district></wmp></wmps>')['WndMsgProcessor'][0]
    check(list(w.keys()) == ['idWMP', 'WMPClsName', 'DrawTool', 'TabBtns', 'DistrictObjs'], 'wmp: body key order follows the document order')
    check(w['TabBtns'] == [{'Title': 'Basics'}, {'Title': '258'}], 'array of records + forced string')
    d0 = w['DistrictObjs'][0]
    check(d0['ShowObjs'][0] == {'UIRes': {'UIResName': 'hm_rs_uires_pic', 'RawPicId': 35, 'm_ufixL': 6, 'm_ufixR': 6, 'm_ufixT': 6, 'm_ufixB': 6, 'm_rcSelect': {'L': 1, 'R': 2, 'T': 3, 'B': 4}},
                                'PosDecoder': {'PDCName': 'hm_posdecoder_dock', 'eDockType': 'DOCK_LEFT', 'm_space1': 5, 'm_space2': 5, 'm_space3': 5, 'm_nThickness': 15}},
          'show pic: fix / select / pos dock')
    check(d0['ShowObjs'][1] == {'UIRes': {'UIResName': 'hm_rs_uires_text', 'Font': 0, 'Color': 1, 'text': '查看皮肤清单', 'Alignment': 1},
                                'PosDecoder': {'PDCName': 'hm_posdecoder_offset', 'm_nOffsetL': 5, 'm_nOffsetT': 5, 'm_nOffsetR': 5, 'm_nOffsetB': 5}},
          'show text + pos offset')
    check(d0['ShowObjs'][2] == {'UIRes': {'UIResName': 'hm_rs_uires_color', 'RawColorId': 3}}, 'show color')
    misc = rt('<events><event name="HM_EVENT_WND_MSG">2</event></events><colors><color id="1" value="#FF5C1F"/></colors>'
              '<fonts><font id="6" face="Microsoft YaHei UI" style="REGULAR" unit="POINT" size="9"/></fonts>'
              '<coords><coord id="1" mark="PropId:258" type="Client"/></coords><msgsinks><sink id="10" mark="PropId:258"/></msgsinks>'
              '<enums><enum name="hm_wmp_button"><id name="EDISTRICTID_BK_NOR">0</id></enum></enums>'
              '<wndstyle corner="ROUND"/><popupskin propid="21"/><pics dir="image"><pic id="35" name="btn_nor.png"/></pics>')
    check(misc['HMEvent'] == [{'HM_EVENT_WND_MSG': 2}] and misc['Color'] == [{'id': 1, 'R': 255, 'G': 92, 'B': 31}], 'events / colors')
    check(misc['Font'] == [{'id': 6, 'FaceName': 'Microsoft YaHei UI', 'Style': 'REGULAR', 'SizeUnit': 'POINT', 'Size': 9}], 'fonts')
    check(misc['CoordinateSystem'] == [{'CSId': 1, 'WndMarkFlag': 'PropId', 'PropId': 258, 'Type': 'Client'}]
          and misc['MsgSink'] == [{'id': 10, 'WndMark': 'PropId', 'PropId': 258}], 'coords / msgsinks')
    check(misc['ENUMDISTRICTID'] == [{'Name': 'hm_wmp_button', 'Ids': {'EDISTRICTID_BK_NOR': 0}}]
          and misc['WndStyle'] == {'Corner': 'ROUND'} and misc['PopupSkin'] == {'PropId': 21}
          and misc['RawPic'] == {'DirPath': 'image', 'PicFiles': [{'id': 35, 'name': 'btn_nor.png'}]}, 'enums / wndstyle / popupskin / pics')
    cfg = rt('<wmps><wmp id="88" class="hm_wmp_msgout"><DrawTool>Gdiplus</DrawTool><MsgOutCfg><BarWMPId>70</BarWMPId><FixedThumbLen>48</FixedThumbLen><AnchorBottom>true</AnchorBottom></MsgOutCfg></wmp></wmps>')['WndMsgProcessor'][0]
    check(cfg['MsgOutCfg'] == {'BarWMPId': 70, 'FixedThumbLen': 48, 'AnchorBottom': True}, 'generic cfg child + bool')
    gen = rt('<FutureSection><Thing><item id="1"/><item id="2"/></Thing><Empty data-object="1"/></FutureSection>')['FutureSection']
    check(gen == {'Thing': [{'id': 1}, {'id': 2}], 'Empty': {}}, 'generic section / array / empty object')

    # 3) errors
    _expect_error('<keelobjs><k id="1" msgsource="sink:10" style="left:10px" wmp="1:[]"/></keelobjs>', 'need coord')
    _expect_error('<keelobjs><k id="1" msgsource="sink:10" coord="1" style="left:10px; top:10px; width:10px; height:10px; color:red" wmp="1:[]"/></keelobjs>', 'unknown property')
    _expect_error('<keelobjs><k id="1" msgsource="sink:10" coord="1" style="top:1px; bottom:2px; width:10px" wmp="1:[]"/></keelobjs>', 'exactly one')
    _expect_error('<keelobjs><k id="1" msgsource="sink:10" coord="1" layout="clientarea" wmp="1:[6" foo="1"/></keelobjs>', 'unknown attribute')
    _expect_error('<keelobjs><k id="1" msgsource="sink:10" coord="1" layout="clientarea" wmp="1:[6" /></keelobjs>', 'expected id:')
    _expect_error('<keelobjs><k id="1" msgsource="window:10" coord="1" layout="clientarea" wmp="1:[]"/></keelobjs>', 'msgsource')
    _expect_error('<wmps><wmp id="4" class="hm_wmp_button"><district id="0"><show res="bitmap" raw="1"/></district></wmp></wmps>', 'pic|text|color')
    _expect_error('<colors><color id="1" value="FFFFFF"/></colors>', '#RRGGBB')
    _expect_error('<keelobjs><k id="1" msgsource="sink:10" coord="1" layout="clientarea" wmp="1:[]"><k id="2" msgsource="sink:10" coord="1" layout="clientarea" wmp="1:[]" parent="1"/></k></keelobjs>', 'pick one')
    _expect_error('<hmskin><keelobjs></hmskin>', 'well-formed', whole=True)   # unclosed tag
    print('  ok   error cases ( 10 )' if not failures else '  ( error cases done )')

    # 4) the exported HTML re-parses to the same tree twice ( idempotent )
    again = to_html(to_manifest(html))
    check(again == html, 'export is idempotent ( html -> json -> html )')
    return failures


# ----------------------------------------------------------------------------
# main
# ----------------------------------------------------------------------------

def main():
    ap = argparse.ArgumentParser(description='hmskin HTML skin <-> manifest converter')
    ap.add_argument('command', nargs='?', choices=['to-html', 'to-manifest'], help='conversion direction')
    ap.add_argument('inputs', nargs='*', help='[input] [output]; defaults: demo skin paths')
    ap.add_argument('--check', action='store_true', help='lint an HTML skin')
    ap.add_argument('--selftest', action='store_true', help='round-trip + snippet tests')
    ap.add_argument('--selftest-manifest', default=DEMO_MANIFEST, help='manifest for --selftest')
    ap.add_argument('-v', '--verbose', action='store_true')
    a = ap.parse_args()

    try:
        if a.selftest:
            failures = selftest(a.selftest_manifest, a.verbose)
            if failures:
                print('htmlskin: SELFTEST FAILED (%d)' % len(failures))
                return 1
            print('htmlskin: SELFTEST ALL GREEN')
            return 0
        if a.check:
            path = a.inputs[0] if a.inputs else DEMO_HTML
            problems = lint(open(path, encoding='utf-8').read())
            for p in problems:
                print('htmlskin: %s: %s' % (os.path.basename(path), p))
            print('htmlskin: CHECK %s (%s)' % ('FAILED' if problems else 'OK', path))
            return 1 if problems else 0
        if a.command == 'to-html':
            src = a.inputs[0] if a.inputs else DEMO_MANIFEST
            dst = a.inputs[1] if len(a.inputs) > 1 else DEMO_HTML
            manifest = json.loads(open(src, encoding='utf-8-sig').read(), object_pairs_hook=OrderedDict)
            html = to_html(manifest)
            open(dst, 'w', encoding='utf-8', newline='\n').write(html)
            print('htmlskin: %s -> %s' % (src, dst))
            return 0
        if a.command == 'to-manifest':
            src = a.inputs[0] if a.inputs else DEMO_HTML
            dst = a.inputs[1] if len(a.inputs) > 1 else DEMO_MANIFEST
            manifest = to_manifest(open(src, encoding='utf-8').read())
            open(dst, 'w', encoding='utf-8', newline='\n').write(dump_manifest(manifest))
            print('htmlskin: %s -> %s' % (src, dst))
            return 0
        ap.print_help()
        return 2
    except SkinError as e:
        print('htmlskin: ERROR: %s' % e)
        return 1


if __name__ == '__main__':
    sys.exit(main())
