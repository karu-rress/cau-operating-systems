# [CAU] Operating Systems

<table>
  <tr>
    <th colspan="4">&lt;운영체제> 과목 정보</th>
  </tr>
  <tr>
    <td><b>개설대학</b></td><td>소프트웨어대학</td>
    <td><b>개설학과</b></td><td>소프트웨어학부</td>
  </tr>
  <tr>
    <td><b>대상학년</b></td><td>3학년</td>
    <td><b>이수구분</b></td><td>전공필수</td>
  </tr>
  <tr>
    <td><b>과목유형</b></td><td>이론강의</td>
    <td><b>영어강의</b></td><td>-</td>
  </tr>
  <tr>
    <td><b>이수학점</b></td><td>3학점</td>
    <td><b>강의시간</b></td><td>3시간</td>
  </tr>
  <tr>
    <th colspan="4">공학교육인증 교과목 정보</th>
  </tr>
  <tr>
    <td><b>공학인증</b></td><td>공학필수</td>
    <td><b>설계학점</b></td><td>-</td>
  </tr>
  <tr>
    <th colspan="4">이수 내역</th>
  </tr>
  <tr>
    <td><b>이수학기</b></td><td>3-1</td>
    <td><b>취득평점</b></td><td>A+(4.5)</td>
  </tr>
</table>

## Project 1
- Automated warehouse implementation

Please refer to `projects/automated_warehouse` directory.

## Project 2
- Crossroads implementation

Please refer to `projects/crossroads` directory.

## How to compile

Ubuntu is recommended
- need to install build-essential, gcc, qemu-system-i386, binutils, perl


In [threads](/threads/) directory, run:
```bash
make && cd build && chmod +x ../../utils/pintos
```

then run above projects.

1. `../../utils/pintos automated_warehouse 5 1A:2B:3C:4B:5C` to run automated warehouse
2. `../../utils/pintos crossroads aAB:bCC:cAA:dAD2.7` to run crossroads
