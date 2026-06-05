.386P
.model flat

   public SetMode_, SetClip_, SetVGA256_,SetColor_
   public HLine_, PutPix_,VSwpscr_,WaitVbl_,VClrbuf_
   public Bump_


.data

xtx dw ?
xty dw ?
xbx dw ?
xby dw ?


; pour sauver l'etat de registres ...
Sal  db ?
Sah  db ?
Sbl  db ?
Sbh  db ?
Scl  db ?
Sch  db ?
Sdl  db ?
Sdh  db ?
Sax  dw ?
Sbx  dw ? 
Scx  dw ? 
Sdx  dw ? 
Seax dd ? 
Sebx dd ? 
Secx dd ? 
Sedx dd ? 


.code

SetMode_ proc
  xor ah,ah
  int 10h
  ret
SetMode_ endp


SetClip_  proc   ; x1,y1,x2,y2 : integer
 mov [xtx], ax 
 mov [xty], dx
 mov [xbx], bx
 mov [xby], cx
 ret
SetClip_ endp

SetVGA256_ proc
  xor ax,13h
  int 10h
  xor ax,ax
 mov [xtx], ax
 mov [xty], ax
  mov ax,319
 mov [xbx], ax
  mov ax,199
 mov [xby], ax
  ret
SetVGA256_ endp

;께께께께께께께께께께께께께께께께께께께께께께께께께께께께께께께께께께께께께께께
; FONCTION WaitVbl : Attends une Synchro Vertical.
;께께께께께께께께께께께께께께께께께께께께께께께께께께께께께께께께께께께께께께께
WaitVbl_ proc
        mov   dx,3DAh
@label1:
        in    al,dx
        and   al,08h
        jnz   @label1
@label2:
        in    al,dx
        and   al,08h
        jz    @label2
        ret
WaitVbl_ endp

;께께께께께께께께께께께께께께께께께께께께께께께께께께께께께께께께께께께께께께께
; FONCTION SetColor(stylo, r,v,b);
;께께께께께께께께께께께께께께께께께께께께께께께께께께께께께께께께께께께께께께께
; al contient le stylo
; dl contient la composante Rouge
; bl contient la composante vert
; cl contient la composante Bleu

SetColor_ proc
        mov   ch,dl             ; sauve dl
        mov   dx, 3C8h         
        out   dx, al
        inc   dx
        mov   al, ch
        out   dx, al
        mov   al, bl
        out   dx, al
        mov   al, cl
        out   dx, al
        ret
SetColor_ endp


; xb => ax
; xe => dx
; y  => bx
; col=> cl
HLine_ proc                     ; xb,xe,y:integer  c:byte
  cmp ax,dx                     ; Compare ax(xb) et dx(xe)
  jb @skip                      ; si ax<dx => ok!
  xchg ax,dx                    ; sinon on inverse
@skip:
  inc dx                         
  sub dx,ax                     ; dx = dx-ax+1 = xe-xb+1

  mov edi,0A0000h            ; Segment video (??)

  shl bx,6
  add di,bx                     ; 320*200<64Ko !!!! pas la peine de edi !!
  shl bx,2
  add di,bx                     
  add di,ax                     ; di=di+y*320+x

  mov al,cl
  mov cx,dx
  shr cx,1
  jnc @skip2
  stosb
@skip2:                         
  mov ah,al
  rep stosw
  ret
HLine_ endp


; ax=X / dx=Y / bl=col
PutPix_ proc                    ; x,y:integer col:byte
           
  mov edi,0A0000h
  add di,ax
  Shl dx,6
  add di,dx
  Shl dx,2
  add di,dx

  mov al,bl
  mov [edi],bl
PutPix_ endp


VSwpscr_  proc                  ; copie un buffer en video
       mov edx,esi
       mov ebx,edi              ; sauve ESI dans EBX

       mov esi,eax             ; esi=eax=buffer
       mov edi,0A0000h
       mov ecx,16000           ; ecx=longueur d'1 ecran 640*480/4
       rep movsd               ; Copie en double word

       mov edi,ebx
       mov esi,edx
       ret
VSwpscr_ endp


VClrbuf_ proc
        mov ebx,edi

        mov edi,eax             ; edi=eax=buffer
        xor eax,eax             ; eax=0000h
        mov ecx,16000d          ; ecx=longueur d'1 ecran 640*480/4
        rep stosd               ; efface l'ecran

        mov edi,ebx
        ret
VClrbuf_ endp



xl dw ?
;yl dw ?
xp dw ?
yp dw ?
i  dw ?
j  dw ?
nx dw ?
ny dw ?

; eax: buffer image / edx: buffer tempo / bx: xlight / cx: ylight
Bump_ proc
   push  esi                     ; on sauve esi
   push  edi                     ; idem pour edi
   mov   esi,eax                 ; esi=eax=source
   mov   edi,edx                 ; edi=edx=destination
   add   edi,321                 ; pix (1,1)
   add   esi,321                 ; pix (1,1)

   Mov   [yp],cx                 ; [yp]=cx=ylight
   Mov   [xl],bx                 ; [xp]=bx=xlight
   Mov   [i],198                 ; [i]=198=200-2

@Yloop:
   mov ax,[xl]
   mov [xp],ax
   Mov   [j],318                 ; [j]=310=320-2

@Xloop:
   Xor   bx,bx                 ; bx=0
   Xor   ax,ax                 ; ax=0
   Mov   al,[esi+1]              ; al=pix(x+1,y)
   Mov   bl,[esi-1]              ; bl=pix(x-1,y)
   Sub   ax,bx                 ; ax=ax-bx=pix(x+1,y)-pix(x-1,y)
   Mov   [nx],ax                 ; [nx]=ax

   Xor   ax,ax                 ; ax=0
   Mov   al,[esi+320]            ; al=pix(x,y+1)
   Mov   bl,[esi-320]            ; bl=pix(x,y-1)
   Sub   ax,bx                 ; ax=ax-bx=pix(x,y+1)-pix(x,y-1)
   Mov   [ny],ax                 ; [ny]=ax

   Mov   ax,[nx]                 ; ax=[nx]
   add   ax,[xp]                 ; ax=ax+[xp]=[nx]+[xp]
   Cwd                           ; on etend le signe a dx
   Xor   ax,dx                   ; ax=ax xor dx
   Sub   ax,dx                   ; ax=ax-dx
   Mov   bx,145 ;128            ; importance de la lumiere sur X 
   Sub   bx,ax                 ; bx=bx-ax=128-ax
   Cmp   bx,0                    ; si bx est plus petit que 0
   Jg    @Bigger 
   xor   ax,ax
   jmp   @Lower
@Bigger:                         ; sinon on se sert de sa valeur

   Mov   ax,[ny]                 ; ax=[ny]
   add   ax,[yp]                 ; ax=ax+[yp]=[ny]+[yp]
   Cwd                           ; on etend le signe a dx
   Xor   ax,dx                   ; ax=ax xor dx
   Sub   ax,dx
   Mov   cx,135 ;128            ; importance de la lumiere sur  Y
   Sub   cx,ax   
   Cmp   cx,0
   Jg    @Bigger2
   xor   ax,ax
   jmp   @Lower

@Bigger2:
   Mov   ax,bx
   Mul   cx      
   shr   ax,8

@Lower:
   mov   [edi],al
   inc   edi
   inc   esi
   dec   [xp]
   Dec   [j]
   Jnz   @Xloop
   dec   [yp]
   Add   edi,2  
   add   esi,2
   Dec   [i]
   Jnz   @Yloop

   pop   edi
   pop   esi
   ret
Bump_ endp


end
; 0 = Faux; Le reste = Vrai;

