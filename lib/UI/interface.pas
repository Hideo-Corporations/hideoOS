{ Hideo OS  –  UI Demo  (1983 style)
  Turbo Pascal / Free Pascal compatible
  Pixelated character-cell UI inspired by early Atari OS screens
}

program HideoOS;

uses
  Crt;

const
  SCREEN_W = 80;
  SCREEN_H = 25;

  { Colour palette – very limited, period-correct }
  COL_BG     = Black;
  COL_FG     = LightGray;
  COL_HI     = White;
  COL_DIM    = DarkGray;
  COL_ACCENT = Cyan;
  COL_WARN   = Yellow;

type
  TRect = record
    X, Y, W, H : Integer;
  end;

{------------------------------------------------------------}
{ Low-level drawing helpers                                  }
{------------------------------------------------------------}

procedure SetCol(fg, bg : Byte);
begin
  TextColor(fg);
  TextBackground(bg);
end;

procedure FillRect(r : TRect; ch : Char; fg, bg : Byte);
var
  i, j : Integer;
begin
  SetCol(fg, bg);
  for j := r.Y to r.Y + r.H - 1 do
  begin
    GotoXY(r.X, j);
    for i := 1 to r.W do
      Write(ch);
  end;
end;

procedure DrawBox(r : TRect; title : string);
var
  i : Integer;
begin
  SetCol(COL_FG, COL_BG);

  { top border }
  GotoXY(r.X, r.Y);
  Write('+');
  for i := 1 to r.W - 2 do Write('-');
  Write('+');

  { sides }
  for i := 1 to r.H - 2 do
  begin
    GotoXY(r.X, r.Y + i); Write('|');
    GotoXY(r.X + r.W - 1, r.Y + i); Write('|');
  end;

  { bottom border }
  GotoXY(r.X, r.Y + r.H - 1);
  Write('+');
  for i := 1 to r.W - 2 do Write('-');
  Write('+');

  { title }
  if Length(title) > 0 then
  begin
    GotoXY(r.X + 2, r.Y);
    SetCol(COL_HI, COL_BG);
    Write(' ', title, ' ');
  end;
end;

procedure DrawHLine(x, y, w : Integer; ch : Char);
var
  i : Integer;
begin
  GotoXY(x, y);
  for i := 1 to w do Write(ch);
end;

{------------------------------------------------------------}
{ UI elements                                                }
{------------------------------------------------------------}

procedure DrawStatusBar;
begin
  SetCol(COL_BG, COL_FG);          { inverted }
  GotoXY(1, 1);
  Write(' HIDEO OS  v1.03                  MEM: 48K   22-DEC-83  12:49 ');
  { fill rest of line }
  while WhereX < SCREEN_W do Write(' ');
end;

procedure DrawMenuBar;
begin
  SetCol(COL_FG, COL_BG);
  GotoXY(1, 2);
  Write('  FILE   EDIT   VIEW   SYSTEM   HELP');
  DrawHLine(1, 3, SCREEN_W, '-');
end;

procedure DrawDesktop;
var
  r : TRect;
begin
  { crude “desktop” background }
  r.X := 1; r.Y := 4; r.W := SCREEN_W; r.H := SCREEN_H - 5;
  FillRect(r, '.', COL_DIM, COL_BG);

  { a couple of “icons” – pure ASCII, very 1983 }
  GotoXY(4, 6);  SetCol(COL_ACCENT, COL_BG); Write('[DISK]');
  GotoXY(4, 7);  SetCol(COL_DIM, COL_BG);    Write(' A:');

  GotoXY(14, 6); SetCol(COL_ACCENT, COL_BG); Write('[SYS]');
  GotoXY(14, 7); SetCol(COL_DIM, COL_BG);    Write(' ROM');

  GotoXY(24, 6); SetCol(COL_ACCENT, COL_BG); Write('[UTIL]');
  GotoXY(24, 7); SetCol(COL_DIM, COL_BG);    Write(' TOOLS');
end;

procedure DrawWindow;
var
  r : TRect;
begin
  r.X := 20; r.Y := 9; r.W := 42; r.H := 11;
  DrawBox(r, 'SYSTEM CONSOLE');

  SetCol(COL_FG, COL_BG);
  GotoXY(22, 11); Write('Hideo OS  –  1983');
  GotoXY(22, 12); Write('Copyright (C) 1983 Hideo Soft');
  GotoXY(22, 14); Write('Ready.');
  GotoXY(22, 15); Write('>');

  { blinking cursor simulation }
  SetCol(COL_HI, COL_BG);
  GotoXY(23, 15); Write('_');
end;

procedure DrawFooter;
begin
  SetCol(COL_BG, COL_FG);
  GotoXY(1, SCREEN_H);
  Write(' F1=HELP  F2=DISK  F10=QUIT                    ATARI-COMPAT 0.071 ');
  while WhereX < SCREEN_W do Write(' ');
end;

{------------------------------------------------------------}
{ Main                                                       }
{------------------------------------------------------------}

begin
  ClrScr;
  CursorOff;

  DrawStatusBar;
  DrawMenuBar;
  DrawDesktop;
  DrawWindow;
  DrawFooter;

  { wait for a key so the screen stays visible }
  ReadKey;

  CursorOn;
  ClrScr;
  TextColor(LightGray);
  TextBackground(Black);
end.
