# writes src/goals.h : places the quests themselves do not name (where the things lie, who has them), taken from the game's data
import pickle
S,Q,I,items=pickle.load(open('q.pkl','rb')); al=pickle.load(open('al.pkl','rb'))
def at(n,k=0): p=al[n][k][0]; return (p[0],p[2])
def mid(ns): p=[at(n) for n in ns]; return (sum(a for a,_ in p)//len(p),sum(b for _,b in p)//len(p))
sc=mid(['Scavenger_spawnpoint_0%d'%i for i in range(1,6)]); nt='It_Plant_UndigestedFireNettle'
wh=[(36226,42795),(16681,32129),(85470,31382),(85588,42049),(84898,37989),(16551,51702)]; tav=(56360,56428)
L=[('Garik_BringMyWeapon',at('Garik_Chest'),'It_GarikSword'),('Garik_GetBow',at('Garik_Bow_Chest'),'It_Garik_Bow'),
('Dirk_Bring_Kazus_Key',at('ep_Kazus_Chest'),'It_Key_Kazus'),('Dirk_Bring_Khadim_Key','Khadim','It_Key_Khadim'),
('Dirk_Bring_Khaif_Key',at('Faring_Troll_Spawn'),'It_Key_Khaif'),('Dirk_Bring_Khalif_Key',at('It_Key_Khalif'),'It_Key_Khalif'),
('Dirk_Bring_Khalil_Key','Harem_Suspect03','It_Key_Khalil'),('Hector_To_Player_GetAmulet',at('It_Artifact_HectorAmulet'),'It_Artifact_HectorAmulet'),
('Kan_prisoner_get_mighty_sword',at('Kan_prisoner_chest'),'GFG_Weapons_1H_Swords_05'),('Ulrich_get_artifact_from_cave',at('ep_Ulrich_Ardea_Necklace'),'ep_Ulrich_Ardea_Necklace'),
('Fritz_find_magic_ore',(47594,-31485),'ep_It_magic_ore',10),('Cornelius_To_Player_GetFireNettle',sc,nt,5),
('Egidius_Bring_Cornelius_Recipe','Cornelius','ep_Recipe_Cornelius'),('Werner_buy_this_artifact','Werner','ep_Werner_Ardea_Necklace'),
('MourningLady_GetTreasure',at('MourningLady_Chest'),'It_Gold',3000),('Meryl_To_Player_StealAmulet','Eberhard','It_Amulet_Eberhard'),
('gatekeeper_get_me_stuff_from_faring',tav,'It_BlackRhobar',10),('Jacob_get_me_booze',(55821,56695),'It_Booze',5),('Hubertus_wife_booze_shopping',(55821,56695),'It_Booze',10),
('Kan_find_armors_and_swords','Fritz','It_SomaSword',3),('Segfried_Wants_Wolf',(90370,-6104),None),('Impress_Girls','Ardea_Girl_01',None),
('Montera_MadAlchimist_Potion','Gorn',None),('Ugly_leader_Kill_Vaingard','Vaingard',None),('Theodor_meat_for_foodstock',(85941,42857),'It_Meat_Raw',15),
('Ignatius_To_Player_BringHealingPlants',(49910,47008),'It_Plant_Health',12),('Ignatius_To_Player_BringHealingPlants',(43153,47251),'It_Plant_Health',12),('Ignatius_To_Player_BringHealingPlants',(38746,45014),'It_Plant_Health',12),
('Ignatius_To_Player_BringManaPlants',(41338,47071),'It_Plant_Mana',12),('Ignatius_To_Player_BringManaPlants',(48534,48686),'It_Plant_Mana',12),('Ignatius_To_Player_BringManaPlants',(45456,46038),'It_Plant_Mana',12)]
for k in (1,2,3): L.append(('Mystic_wanderer_Bring_Armor_piece',at('Mystic_Wanderer_piece_0%d'%k),'It_Mystic_Wanderer_piece_0%d'%k))
for w in ('Conz_Ardea_Ring','Werner_Ardea_Necklace','Severin_Ardea_Ring','Segfried_Ardea_Necklace'): L.append(('Theodor_bring_all_ardea_artifacts',w.split('_')[0],'ep_'+w))
L.append(('Theodor_bring_all_ardea_artifacts',at('ep_Ulrich_Ardea_Necklace'),'ep_Ulrich_Ardea_Necklace'))
for a in 'Kazus Khalil Khaif Khalif Khadim'.split(): L.append(('Gunther_To_Player_AnicientArtifact',at('ep_Hashishin_merchant_chest'),'ep_%s_Artifact'%a))
for p in wh[2:5]: L.append(('Theodor_wheat_for_foodstock',p,'It_WheatSack',20))
for p in (wh[0],wh[1]): L.append(('Kan_prisoner_give_food_to_family',p,'It_WheatSack',10))
for n in ('ep_Anog','Gorn','Thorus','Lee','Kan'): L.append(('Reunite_Myrtana',n,None))
for n,q in (('Oswald','Oswald_Stop_Bird_Nuisance'),('Meryl','Meryl_To_Player_StealAmulet'),('Eberhard','Eberhard_To_Player_StopMeryl'),('Anton','Anton_To_Player_BarnabasHasnotPaid'),('Boris','Boris_Bison_Hunting'),('Cornelius','Cornelius_To_Player_GetFireNettle')):
    assert q in Q; L.append(('Anog_To_Player_GetRecommendations',n,'?'+q))   # '?' = until this quest is taken
o='// made by goals.py: quest, person (or place x,z), thing that ends the search, how many\nstatic const struct{const char*q,*who,*item;int n,x,z;}goal[]={\n'
for l in L:
    q,w,i=l[:3]; n=l[3] if len(l)>3 else 1; assert q in Q,q
    if isinstance(w,str): assert w in al,w
    x,z=(0,0) if isinstance(w,str) else w
    o+='{"%s",%s,%s,%d,%d,%d},\n'%(q,'"%s"'%w if isinstance(w,str) else 0,'"%s"'%i if i else 0,n,x,z)
open('src/goals.h','w').write(o+'};\n'); print(len(L),len({l[0] for l in L}))
t0=[q for q in Q if Q[q]['Type']=='0' and q not in {l[0] for l in L}]; print('things without a place:',t0)
