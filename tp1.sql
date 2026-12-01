create table s
( snum varchar(5) primary key,
sname varchar(50) not null,
status int not null,
city varchar(50) not null
);
create table p
( pnum varchar(5) primary key,
pname varchar(50) not null,
color varchar(50) not null,
weight decimal(10,2) not null,
city varchar(50) not null
);
create table sp
( snum varchar(5) not null,
pnum varchar(5) not null,
qty int not null,
constraint pk_sp primary key (snum, pnum),
constraint fk_sp_s foreign key (snum) references s(snum),
constraint fk_sp_p foreign key (pnum) references p(pnum)
);
insert into s (snum, sname, status, city) 
values ('S1', 'Smith', 20, 'London'),
('S2', 'Jones', 10, 'Paris'),
('S3', 'Blake', 30, 'Paris'),
('S4', 'Clark', 20, 'London'),
('S5', 'Adams', 30, 'Athens');
insert into p (pnum, pname, color, weight, city) 
values ('P1', 'Nut', 'Red', 12.00, 'London'),
('P2', 'Bolt', 'Green', 17.00, 'Paris'),
('P3', 'Screw', 'Blue', 17.00, 'Rome'),
('P4', 'Screw', 'Red', 14.00, 'London'),
('P5', 'Camshaft', 'Blue', 12.00, 'Paris'),
('P6', 'Cog', 'Red', 19.00, 'London');
insert into sp (snum, pnum, qty)
values ('S1', 'P1', 300),
('S1', 'P2', 200),
('S1', 'P3', 400),
('S1', 'P4', 200),
('S1', 'P5', 100),
('S1', 'P6', 100),
('S2', 'P1', 300),
('S2', 'P2', 400),
('S3', 'P2', 200),
('s4', 'p2', 200),
('S4', 'P4', 300),
('s4', 'p5', 400);
--R1
select * from s;
--R2
select sname , status from s
where city ='paris';
--3
select sname , status from s
where city ='paris'
order by status desc;
--4
select s.snum , p.pnum 
from s , p  
where s.city = p.city;
--5
select sp.snum , p.pname
from sp , p
where sp.pnum = p.pnum ;
--6
select s.sname , p.pname
from s , p , sp
where s.snum = sp.snum and p.pnum = sp.pnum;
--7
select sp.snum , sp.pnum
from sp , s , p
where sp.snum = s.snum and sp.pnum = p.pnum and s.city = p.city;



